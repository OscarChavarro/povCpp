#include <cmath>
#include <gtest/gtest.h>
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "java/util/TreeMap.txx"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/PolygonMeasurer.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/PolygonTestFiles.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/PolygonTriangulator.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/centroidalVoronoi/OptimizedTriangulator.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/conforming/ConformingTriangulator.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/delaunay/DelaunayTriangulator.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/delaunayRefinement/RefinedTriangulator.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/gabriel/GabrielTriangulator.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/earClipping/EarClippingTriangulator.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/monotoneDecomposition/MonotoneDecompositionTriangulator.h"
#include "vsdk/toolkit/environment/geometry/surface/polygon/Polygon2D.h"
#include "vsdk/toolkit/environment/geometry/element/Vertex2D.h"
#include "vsdk/toolkit/environment/geometry/surface/polygon/_Polygon2DContour.h"

namespace {

class TriangulationEdge {
public:
    int start;
    int end;

    int compareTo(const TriangulationEdge& other) const
    {
        return start != other.start ? start - other.start : end - other.end;
    }
};

// Edges of the triangles, in counterclockwise order.
class EdgeSet {
public:
    explicit EdgeSet(const PolygonTriangulation& triangulation)
        : hasDuplicates(false)
    {
        for (long triangle = 0; triangle < triangulation.getTriangleCount(); ++triangle) {
            for (int i = 0; i < 3; ++i) {
                const TriangulationEdge edge = {triangulation.getTriangleVertexIndex(triangle, i),
                    triangulation.getTriangleVertexIndex(triangle, (i + 1) % 3)};
                if (edges.add(edge)) {
                    list.add(edge);
                }
                else {
                    hasDuplicates = true;
                }
            }
        }
    }

    // An edge is repeated only when there are overlapping triangles.
    bool hasRepeatedEdges() const { return hasDuplicates; }

    long size() const { return list.size(); }
    const TriangulationEdge& get(long i) const { return list.get(i); }

    bool isBoundary(const TriangulationEdge& edge) const
    {
        return !edges.contains(TriangulationEdge{edge.end, edge.start});
    }

private:
    java::TreeSet<TriangulationEdge> edges;
    java::ArrayList<TriangulationEdge> list;
    bool hasDuplicates;
};

typedef void (*TriangulationCheck)(const Polygon2D&, const PolygonTriangulation&);

}

static void addSquare(Polygon2D& polygon, double minimum, double maximum, bool isClockwise)
{
    polygon.addVertex(minimum, minimum);
    if (isClockwise) {
        polygon.addVertex(minimum, maximum);
        polygon.addVertex(maximum, maximum);
        polygon.addVertex(maximum, minimum);
    }
    else {
        polygon.addVertex(maximum, minimum);
        polygon.addVertex(maximum, maximum);
        polygon.addVertex(minimum, maximum);
    }
}

static void checkSquareWithHole(const PolygonTriangulator& triangulator,
    bool isOuterClockwise, bool isHoleClockwise)
{
    Polygon2D polygon;
    addSquare(polygon, 0.0, 4.0, isOuterClockwise);
    polygon.nextLoop();
    addSquare(polygon, 1.0, 3.0, isHoleClockwise);

    const PolygonTriangulation triangulation = triangulator.triangulate(polygon);

    EXPECT_EQ(8, triangulation.getInputVertexCount());
    EXPECT_EQ(8, triangulation.getVertexCount());
    EXPECT_EQ(8, triangulation.getTriangleCount());
    EXPECT_TRUE(triangulation.getVertex(4) == Vector2Dd(1.0, 1.0));
    double area = 0.0;
    for (long int i = 0; i < triangulation.getTriangleCount(); ++i) {
        EXPECT_GT(triangulation.computeSignedArea(i), 0.0);
        area += triangulation.computeSignedArea(i);
    }
    EXPECT_NEAR(12.0, area, 1e-12);
}

static const double AREA_TOLERANCE = 1e-9;

// Guarantees of the refinement: see RefinedTriangulator.cpp.
static const double REFINED_MINIMUM_ANGLE = 20.7;
static const double REFINED_SAFE_INPUT_ANGLE = 60.0;
static const double REFINED_MAXIMUM_EDGE = 1.4;

// Lowest mean regularity accepted in the optimized triangulations.
static const double OPTIMIZED_MINIMUM_REGULARITY = 0.7;

static const long MINIMUM_NUMBER_OF_EXAMPLES = 86;

// Smallest angle, in degrees, between boundary edges that share a vertex.
static double smallestBoundaryAngle(const PolygonTriangulation& triangulation, const EdgeSet& edges)
{
    const double pi = java::Math::PI;
    java::ArrayList<java::ArrayList<double>> directions;
    for (long i = 0; i < triangulation.getVertexCount(); ++i) {
        directions.add(java::ArrayList<double>());
    }
    for (long i = 0; i < edges.size(); ++i) {
        const TriangulationEdge& edge = edges.get(i);
        if (edges.isBoundary(edge)) {
            const Vector2Dd vector = triangulation.getVertex(edge.end).subtract(
                triangulation.getVertex(edge.start));
            const double direction = std::atan2(vector.y, vector.x);
            directions.get(edge.start).add(direction);
            directions.get(edge.end).add(direction > 0.0 ? direction - pi : direction + pi);
        }
    }

    double smallest = 2.0 * pi;
    for (long i = 0; i < directions.size(); ++i) {
        java::ArrayList<double>& angles = directions.get(i);
        angles.sort(nullptr);
        for (long j = 0; j < angles.size(); ++j) {
            const double next = j + 1 < angles.size() ? angles.get(j + 1) : angles.get(0) + 2.0 * pi;
            smallest = java::Math::min(smallest, next - angles.get(j));
        }
    }
    return java::Math::toDegrees(smallest);
}

static void checkCoverage(const Polygon2D& polygon, const PolygonTriangulation& triangulation,
    const EdgeSet& edges)
{
    const BoundingBox2D box = PolygonMeasurer::boundingBox(polygon);
    const double tolerance = AREA_TOLERANCE * box.width() * box.height();
    const double expectedArea = PolygonMeasurer::area(polygon);
    double totalArea = 0.0;
    bool areCounterclockwise = true;
    bool areInside = true;
    for (long triangle = 0; triangle < triangulation.getTriangleCount(); ++triangle) {
        const double area = triangulation.computeSignedArea(triangle);
        const Vector2Dd& a = triangulation.getTriangleVertex(triangle, 0);
        const Vector2Dd& b = triangulation.getTriangleVertex(triangle, 1);
        const Vector2Dd& c = triangulation.getTriangleVertex(triangle, 2);
        totalArea += area;
        areCounterclockwise = areCounterclockwise && area > 0.0;
        // The centroid of a sliver may be rounded to the other side of an edge.
        areInside = areInside && (area < tolerance ||
            PolygonMeasurer::contains(polygon, (a.x + b.x + c.x) / 3.0, (a.y + b.y + c.y) / 3.0));
    }
    EXPECT_NEAR(expectedArea, totalArea, tolerance) << "the triangles do not cover the polygon area";
    EXPECT_TRUE(areCounterclockwise) << "there is a degenerate or inverted triangle";
    EXPECT_TRUE(areInside) << "there is a triangle outside of the polygon";
    EXPECT_TRUE(expectedArea <= tolerance || triangulation.getTriangleCount() > 0)
        << "there are no triangles";
    EXPECT_FALSE(edges.hasRepeatedEdges()) << "there are overlapping triangles";
}

static bool preservesInputVertices(const Polygon2D& polygon,
    const PolygonTriangulation& triangulation)
{
    long index = 0;
    for (long i = 0; i < polygon.loops.size(); ++i) {
        const java::ArrayList<Vertex2D>& loop = polygon.loops.get(i)->vertices;
        for (long j = 0; j < loop.size(); ++j) {
            if (index >= triangulation.getVertexCount() ||
                !(triangulation.getVertex(index) == Vector2Dd(loop.get(j).x, loop.get(j).y))) {
                return false;
            }
            ++index;
        }
    }
    return index == triangulation.getInputVertexCount();
}

static void checkTriangulation(const Polygon2D& polygon, const PolygonTriangulation& triangulation)
{
    EXPECT_TRUE(preservesInputVertices(polygon, triangulation))
        << "the input vertices are not preserved";
    checkCoverage(polygon, triangulation, EdgeSet(triangulation));
}

// Angle at `a`, in degrees.
static double angleAt(const Vector2Dd& a, const Vector2Dd& b, const Vector2Dd& c)
{
    const Vector2Dd u = b.subtract(a);
    const Vector2Dd v = c.subtract(a);
    return java::Math::toDegrees(
        std::atan2(java::Math::abs(u.x * v.y - u.y * v.x), u.x * v.x + u.y * v.y));
}

static double smallestAngle(const PolygonTriangulation& triangulation)
{
    double smallest = 180.0;
    for (long triangle = 0; triangle < triangulation.getTriangleCount(); ++triangle) {
        for (int i = 0; i < 3; ++i) {
            smallest = java::Math::min(smallest, angleAt(
                triangulation.getTriangleVertex(triangle, i),
                triangulation.getTriangleVertex(triangle, (i + 1) % 3),
                triangulation.getTriangleVertex(triangle, (i + 2) % 3)));
        }
    }
    return smallest;
}

// The regularity of a triangle, 4 sqrt(3) area / (sum of squared edges), is 1 if it is equilateral,
// and 0 if it is degenerate.
static double meanRegularity(const PolygonTriangulation& triangulation)
{
    double sum = 0.0;
    for (long triangle = 0; triangle < triangulation.getTriangleCount(); ++triangle) {
        double sumOfSquaredEdges = 0.0;
        for (int i = 0; i < 3; ++i) {
            const Vector2Dd edge = triangulation.getTriangleVertex(triangle, (i + 1) % 3).subtract(
                triangulation.getTriangleVertex(triangle, i));
            sumOfSquaredEdges += edge.x * edge.x + edge.y * edge.y;
        }
        sum += 4.0 * java::Math::sqrt(3.0) * triangulation.computeSignedArea(triangle) /
            sumOfSquaredEdges;
    }
    return sum / triangulation.getTriangleCount();
}

static void checkRefinement(const Polygon2D& polygon, const PolygonTriangulation& triangulation)
{
    const double triangleArea =
        PolygonMeasurer::area(polygon) / static_cast<int>(RefinedTriangulator::DEFAULT_TRIANGLE_COUNT);
    const double desiredEdgeLength = java::Math::sqrt(4.0 * triangleArea / java::Math::sqrt(3.0));
    const EdgeSet edges(triangulation);
    double longestEdge = 0.0;
    for (long i = 0; i < edges.size(); ++i) {
        const Vector2Dd& start = triangulation.getVertex(edges.get(i).start);
        const Vector2Dd& end = triangulation.getVertex(edges.get(i).end);
        longestEdge = java::Math::max(longestEdge, end.subtract(start).length());
    }
    EXPECT_LE(longestEdge, REFINED_MAXIMUM_EDGE * desiredEdgeLength * (1.0 + 1e-9))
        << "there is an edge longer than requested";
    if (smallestBoundaryAngle(triangulation, edges) >= REFINED_SAFE_INPUT_ANGLE) {
        EXPECT_GE(smallestAngle(triangulation), REFINED_MINIMUM_ANGLE)
            << "there is an angle below the guaranteed minimum";
    }
}

// Contour that crosses itself many times.
static void addCrossings(Polygon2D& polygon)
{
    static const double VERTICES[][2] = {
        {16.0, 13.0}, {7.0, 6.0}, {20.0, 16.0}, {1.0, 20.0}, {6.0, 19.0},
        {7.0, 15.0}, {6.0, 19.0}, {1.0, 1.0}, {14.0, 7.0}
    };
    for (const double (&vertex)[2] : VERTICES) {
        polygon.addVertex(vertex[0], vertex[1]);
    }
}

// `check` is null if the algorithm does not have guarantees of its own.
static void checkExamples(const PolygonTriangulator& triangulator,
    const java::ArrayList<java::String>& exclusions, TriangulationCheck check)
{
    const java::ArrayList<java::String> names = PolygonTestFiles::names();
    ASSERT_GE(names.size(), MINIMUM_NUMBER_OF_EXAMPLES);
    for (long i = 0; i < names.size(); ++i) {
        if (exclusions.contains(names.get(i))) {
            continue;
        }
        SCOPED_TRACE(names.get(i).c_str());
        Polygon2D polygon;
        ASSERT_TRUE(PolygonTestFiles::read(names.get(i), polygon));
        const PolygonTriangulation triangulation = triangulator.triangulate(polygon);
        checkTriangulation(polygon, triangulation);
        if (check != nullptr && triangulation.getTriangleCount() > 0) {
            check(polygon, triangulation);
        }
    }
}

// For the algorithms that support any polygon.
static void checkAllPolygons(const PolygonTriangulator& triangulator,
    TriangulationCheck check = nullptr)
{
    checkExamples(triangulator, java::ArrayList<java::String>(), check);

    SCOPED_TRACE("crossings");
    Polygon2D polygon;
    addCrossings(polygon);
    const PolygonTriangulation triangulation = triangulator.triangulate(polygon);
    ASSERT_GT(triangulation.getTriangleCount(), 0);
    checkTriangulation(polygon, triangulation);
    if (check != nullptr) {
        check(polygon, triangulation);
    }
}

TEST(PolygonTriangulatorTest, MonotoneDecompositionCoversSquareWithHole)
{
    // 1. Arrange
    MonotoneDecompositionTriangulator triangulator;

    // Action / Assert
    checkSquareWithHole(triangulator, false, true);
    checkSquareWithHole(triangulator, false, false);
    checkSquareWithHole(triangulator, true, true);
    checkSquareWithHole(triangulator, true, false);
}

TEST(PolygonTriangulatorTest, EarClippingCoversSquareWithHole)
{
    // 1. Arrange
    EarClippingTriangulator triangulator;

    // Action / Assert
    checkSquareWithHole(triangulator, false, true);
    checkSquareWithHole(triangulator, false, false);
    checkSquareWithHole(triangulator, true, true);
    checkSquareWithHole(triangulator, true, false);
}

TEST(PolygonTriangulatorTest, MonotoneDecompositionOfEmptyPolygonHasNoTriangles)
{
    // 1. Arrange
    const Polygon2D polygon;

    // Action
    const PolygonTriangulation triangulation = MonotoneDecompositionTriangulator().triangulate(polygon);

    // Assert
    EXPECT_EQ(0, triangulation.getVertexCount());
    EXPECT_EQ(0, triangulation.getTriangleCount());
}

TEST(PolygonTriangulatorTest, EarClippingOfEmptyPolygonHasNoTriangles)
{
    // 1. Arrange
    const Polygon2D polygon;

    // Action
    const PolygonTriangulation triangulation = EarClippingTriangulator().triangulate(polygon);

    // Assert
    EXPECT_EQ(0, triangulation.getVertexCount());
    EXPECT_EQ(0, triangulation.getTriangleCount());
}

TEST(PolygonTriangulatorTest, AddedVerticesFollowTheOnesOfThePolygon)
{
    // 1. Arrange
    Polygon2D polygon;
    addSquare(polygon, 0.0, 2.0, false);

    // Action
    PolygonTriangulation triangulation(polygon);

    // Assert
    EXPECT_EQ(0, triangulation.getTriangleCount());

    // Action
    const int vertexIndex = triangulation.addVertex(Vector2Dd(1.0, 1.0));
    triangulation.addTriangle(0, 1, 4);
    const double signedArea = triangulation.computeSignedArea(0);

    // Assert
    EXPECT_EQ(4, vertexIndex);
    EXPECT_EQ(4, triangulation.getInputVertexCount());
    EXPECT_EQ(5, triangulation.getVertexCount());
    EXPECT_EQ(4, triangulation.getTriangleVertexIndex(0, 2));
    EXPECT_DOUBLE_EQ(1.0, signedArea);
}

TEST(PolygonTriangulatorTest, monotoneDecomposition)
{
    // Action
    const java::ArrayList<java::String> exclusions = PolygonTestFiles::monotoneExclusions();

    // Assert
    ASSERT_GT(exclusions.size(), 0);

    // Action / Assert
    checkExamples(MonotoneDecompositionTriangulator(), exclusions,
        [](const Polygon2D&, const PolygonTriangulation& triangulation) {
            EXPECT_EQ(triangulation.getInputVertexCount(), triangulation.getVertexCount())
                << "there are added vertices";
        });
}

TEST(PolygonTriangulatorTest, earClipping)
{
    // Action
    const java::ArrayList<java::String> exclusions = PolygonTestFiles::monotoneExclusions();

    // Assert
    ASSERT_GT(exclusions.size(), 0);

    // Action / Assert
    checkExamples(EarClippingTriangulator(), exclusions,
        [](const Polygon2D&, const PolygonTriangulation& triangulation) {
            EXPECT_EQ(triangulation.getInputVertexCount(), triangulation.getVertexCount())
                << "there are added vertices";
        });
}

TEST(PolygonTriangulatorTest, delaunay)
{
    // Action / Assert
    checkAllPolygons(DelaunayTriangulator());
}

TEST(PolygonTriangulatorTest, conforming)
{
    // Action / Assert
    checkAllPolygons(ConformingTriangulator());
}

TEST(PolygonTriangulatorTest, gabriel)
{
    // Action / Assert
    checkAllPolygons(GabrielTriangulator());
}

TEST(PolygonTriangulatorTest, delaunayRefinement)
{
    // Action / Assert
    checkAllPolygons(RefinedTriangulator(), checkRefinement);
}

TEST(PolygonTriangulatorTest, centroidalVoronoi)
{
    // Action / Assert
    checkAllPolygons(OptimizedTriangulator(),
        [](const Polygon2D&, const PolygonTriangulation& triangulation) {
            EXPECT_GE(meanRegularity(triangulation), OPTIMIZED_MINIMUM_REGULARITY)
                << "the triangles are not regular enough";
        });
}
