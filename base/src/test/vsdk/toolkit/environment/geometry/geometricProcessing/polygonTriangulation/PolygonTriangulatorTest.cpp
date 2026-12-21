#include <cmath>
#include <gtest/gtest.h>
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "java/util/TreeMap.txx"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/PolygonMeasurer.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/mesherLevel/_MesherLevel.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/_TriangulationBuilder.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/_ConstrainedMesh.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/encroachedSegments/_EncroachedSubsegmentsLevelBase.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarPredicates.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/PolygonTestFiles.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/PolygonTriangulator.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/TriangulationConstraints.h"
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

struct InvalidZoneGeometry {
    bool equals(const InvalidZoneGeometry&) const { return false; }
};

struct InvalidZoneTriangulation {
    typedef Vector2Dd Point;
    typedef int VertexHandle;
    enum { VERTEX, FACE };
    InvalidZoneGeometry geometry(int) const { return InvalidZoneGeometry(); }
};

struct InvalidZoneTraits {
    struct Zone {
        int locateType;
        java::ArrayList<int> boundaryEdges;
        Zone() : locateType(InvalidZoneTriangulation::FACE) {}
    };
};

struct InvalidZoneVisitor {
    void beforeConflicts(int, const Vector2Dd&) {}
    void beforeInsertion(int, const Vector2Dd&, InvalidZoneTraits::Zone&) {}
    void afterInsertion(int) {}
    void afterNoInsertion(int, const Vector2Dd&, InvalidZoneTraits::Zone&) {}
};

class InvalidZoneLevel : public _MesherLevel<InvalidZoneTriangulation, InvalidZoneLevel, int,
    _NullMesherLevel, InvalidZoneTraits> {
public:
    explicit InvalidZoneLevel(_NullMesherLevel& previous)
        : _MesherLevel<InvalidZoneTriangulation, InvalidZoneLevel, int, _NullMesherLevel, InvalidZoneTraits>(previous),
          restored(false), inserted(false) {}

    bool restored;
    bool inserted;
    InvalidZoneTriangulation triangulationValue;
    InvalidZoneTriangulation& triangulationRefImpl() { return triangulationValue; }
    Vector2Dd refinementPointImpl(int) { return Vector2Dd(0, 0); }
    void beforeConflictsImpl(int, const Vector2Dd&) { restored = false; }
    InvalidZoneTraits::Zone conflictsZoneImpl(const Vector2Dd&, int) { return InvalidZoneTraits::Zone(); }
    void afterNoInsertionImpl(int, const Vector2Dd&, InvalidZoneTraits::Zone&) { restored = true; }
    _RefinementPointStatus checkOwnRefinementPointImpl(const Vector2Dd&, InvalidZoneTraits::Zone&) { return PERMITTED; }
    void beforeInsertionImpl(int, const Vector2Dd&, InvalidZoneTraits::Zone&) {}
    int insertImpl(const Vector2Dd&, InvalidZoneTraits::Zone&) { inserted = true; return 0; }
    void afterInsertionImpl(int) {}
    bool isToBeRefinedEmptyImpl() const { return true; }
    int getNextElementImpl() const { return 0; }
};

TEST(PolygonTriangulatorTest, RejectsAnEmptyConflictZoneBeforeInsertion)
{
    _NullMesherLevel previous;
    InvalidZoneLevel level(previous);
    InvalidZoneVisitor visitor;
    EXPECT_THROW(level.tryToRefineElement(0, visitor), VSDKFatalException);
    EXPECT_TRUE(level.restored);
    EXPECT_FALSE(level.inserted);
}

TEST(PolygonTriangulatorTest, KeepsBoundaryEdgeKeysDistinctForLargeVertexIndices)
{
    Polygon2D polygon;
    PolygonTriangulation triangulation(polygon);
    for (int i = 0; i < 65537; ++i) triangulation.addVertex(Vector2Dd(i, 0));
    triangulation.addTriangle(1, 0, 3);
    triangulation.addTriangle(65535, 2, 4);
    java::ArrayList<_ConstraintPiece> pieces;
    _TriangulationBuilder::markEdges(triangulation, pieces);
    EXPECT_TRUE(triangulation.isTriangleEdgeOnBoundary(0, 0));
    EXPECT_EQ(-1, triangulation.getTriangleEdgeSegment(0, 0));
}

TEST(PolygonTriangulatorTest, FindsAnAdjacentVertexInAThinConflictZone)
{
    // Build the adjacency at a comfortable scale, then restore the nearly
    // coincident coordinates captured from a real constraint arrangement.
    _ConstrainedMesh mesh;
    const Vector2Dd a(1.4562179243950775, 2.4368411534883725);
    const Vector2Dd b(1.4490503790035585, 2.4397690514687658);
    const Vector2Dd point(1.4498386656883653, 2.4394470412314608);
    const Vector2Dd other(1.4522846049802001, 2.4384478901523199);
    const auto va = mesh.insert(a);
    const auto vb = mesh.insert(b);
    const auto vp = mesh.insert(Vector2Dd(point.x + 0.00012, point.y + 0.0003));
    const auto vo = mesh.insert(Vector2Dd(other.x - 0.00012, other.y - 0.0003));
    mesh.insertConstraint(va, vb);
    vp->setPoint(point);
    vo->setPoint(other);
    _ConstrainedMesh::FaceHandle face;
    int index = 0;
    ASSERT_TRUE(mesh.isEdge(va, vb, face, index));
    _EncroachedSubsegmentsLevelBase<_ConstrainedMesh> level(mesh);
    const auto zone = level.conflictsZoneImpl(point, _ConstrainedMesh::Edge(face, index));
    EXPECT_EQ(_ConstrainedMesh::VERTEX, zone.locateType);
    EXPECT_EQ(vp, zone.locatedFace->vertex(zone.locatedIndex));
    const auto opposite = mesh.mirrorEdge(_ConstrainedMesh::Edge(face, index));
    const auto oppositeZone = level.conflictsZoneImpl(point, opposite);
    EXPECT_EQ(_ConstrainedMesh::VERTEX, oppositeZone.locateType);
    EXPECT_EQ(vp, oppositeZone.locatedFace->vertex(oppositeZone.locatedIndex));
}

TEST(PolygonTriangulatorTest, SnapsASplitNearAnAdjacentVertex)
{
    // The positions reproduce a rounded split in a very thin mesh.
    _ConstrainedMesh mesh;
    const Vector2Dd a(1.030406386066764, 2.6970246734397669);
    const Vector2Dd b(1.0304063860667654, 2.6970246734397665);
    const Vector2Dd point(1.0304063860667649, 2.6970246734397669);
    const Vector2Dd adjacent(1.0304063860667645, 2.6970246734397669);
    const Vector2Dd other(1.0304063860667672, 2.6970246734397656);
    const auto va = mesh.insert(Vector2Dd(0, 0));
    const auto vb = mesh.insert(Vector2Dd(1, 0));
    const auto vc = mesh.insert(Vector2Dd(0.5, 1));
    const auto vd = mesh.insert(Vector2Dd(0.5, -1));
    mesh.insertConstraint(va, vb);
    va->setPoint(a);
    vb->setPoint(b);
    vc->setPoint(adjacent);
    vd->setPoint(other);
    _ConstrainedMesh::FaceHandle face;
    int index = 0;
    ASSERT_TRUE(mesh.isEdge(va, vb, face, index));
    _EncroachedSubsegmentsLevelBase<_ConstrainedMesh> level(mesh);
    EXPECT_FALSE(mesh.testConflict(point, face));
    EXPECT_FALSE(mesh.testConflict(point, face->neighbor(index)));
    EXPECT_EQ(adjacent, level.maybeSnapToExistingVertex(_ConstrainedMesh::Edge(face, index), point));
    EXPECT_EQ(adjacent, level.maybeSnapToExistingVertex(mesh.mirrorEdge(_ConstrainedMesh::Edge(face, index)), point));
}

TEST(PolygonTriangulatorTest, KeepsARepresentableSplitAwayFromAdjacentVertices)
{
    _ConstrainedMesh mesh;
    const auto a = mesh.insert(Vector2Dd(0, 0));
    const auto b = mesh.insert(Vector2Dd(1, 0));
    mesh.insert(Vector2Dd(0.5, 0.2));
    mesh.insert(Vector2Dd(0.5, -0.2));
    mesh.insertConstraint(a, b);
    _ConstrainedMesh::FaceHandle face;
    int index = 0;
    ASSERT_TRUE(mesh.isEdge(a, b, face, index));
    _EncroachedSubsegmentsLevelBase<_ConstrainedMesh> level(mesh);
    const Vector2Dd point(0.5, 0);
    EXPECT_EQ(point, level.maybeSnapToExistingVertex(_ConstrainedMesh::Edge(face, index), point));
    const Vector2Dd offSegment(0.5, 0.2);
    EXPECT_EQ(offSegment, level.maybeSnapToExistingVertex(_ConstrainedMesh::Edge(face, index), offSegment));
}

TEST(PolygonTriangulatorTest, SnapsToTheNearestVertexOfAnUlpsLongSegment)
{
    // The vertices of this real segment are only a few representable values apart.
    _ConstrainedMesh mesh;
    const Vector2Dd a(1.0149999999999781, 2.7649999999999926);
    const Vector2Dd b(1.0149999999999739, 2.7649999999999912);
    const Vector2Dd point(1.0149999999999757, 2.7649999999999912);
    const Vector2Dd adjacent(1.0149999999999768, 2.7649999999999921);
    const Vector2Dd other(1.0149999999999855, 2.7649999999999957);
    const auto va = mesh.insert(Vector2Dd(0, 0));
    const auto vb = mesh.insert(Vector2Dd(1, 0));
    const auto vc = mesh.insert(Vector2Dd(0.5, 1));
    const auto vd = mesh.insert(Vector2Dd(0.5, -1));
    mesh.insertConstraint(va, vb);
    va->setPoint(a);
    vb->setPoint(b);
    vc->setPoint(adjacent);
    vd->setPoint(other);
    _ConstrainedMesh::FaceHandle face;
    int index = 0;
    ASSERT_TRUE(mesh.isEdge(va, vb, face, index));
    _EncroachedSubsegmentsLevelBase<_ConstrainedMesh> level(mesh);
    EXPECT_EQ(adjacent, level.maybeSnapToExistingVertex(_ConstrainedMesh::Edge(face, index), point));
}

TEST(PolygonTriangulatorTest, SegmentCanHaveNoExactlyCollinearInteriorDouble)
{
    // The endpoints from Patch421 differ by 73 X ulps and 15 Y ulps.
    const Vector2Dd a(1.0149999999999675, 2.2049999999999863);
    const Vector2Dd b(1.0149999999999837, 2.204999999999993);
    int interiorXCount = 0;
    for (double x = std::nextafter(a.x, b.x); x < b.x; x = std::nextafter(x, b.x)) {
        ++interiorXCount;
        for (double y = a.y; y <= b.y; y = std::nextafter(y, b.y)) {
            EXPECT_NE(0, _PlanarPredicates::orientation(a, b, Vector2Dd(x, y)));
            if (y == b.y) break;
        }
    }
    EXPECT_EQ(72, interiorXCount);
}

class TestEncroachedLevel : public _EncroachedSubsegmentsLevelBase<_ConstrainedMesh> {
public:
    explicit TestEncroachedLevel(_ConstrainedMesh& mesh) : _EncroachedSubsegmentsLevelBase<_ConstrainedMesh>(mesh) {}
    void setEndpoints(_ConstrainedMesh::VertexHandle start, _ConstrainedMesh::VertexHandle end) {
        startVertex = start;
        endVertex = end;
    }
};

TEST(PolygonTriangulatorTest, RejectsARefinementVertexThatDoesNotSplitTheEdge)
{
    _ConstrainedMesh mesh;
    const auto a = mesh.insert(Vector2Dd(0, 0));
    const auto b = mesh.insert(Vector2Dd(1, 0));
    const auto c = mesh.insert(Vector2Dd(1, 1));
    const auto d = mesh.insert(Vector2Dd(0, 1));
    _ConstrainedMesh::FaceHandle face;
    int index = 0;
    const bool acIsEdge = mesh.isEdge(a, c, face, index);
    const auto start = acIsEdge ? b : a;
    const auto point = acIsEdge ? d : c;
    ASSERT_FALSE(mesh.isEdge(start, point, face, index));
    TestEncroachedLevel level(mesh);
    level.setEndpoints(start, b);
    EXPECT_THROW(level.afterInsertionImpl(point), VSDKFatalException);
}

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

static const long MINIMUM_NUMBER_OF_EXAMPLES = 99;

// Examples with constraints, from the example 87 on.
static const long MINIMUM_NUMBER_OF_CONSTRAINT_EXAMPLES = 13;

// Distance, relative to the size of the polygon, under which a point is on a segment.
static const double ON_SEGMENT_TOLERANCE = 1e-11;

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

static void checkLongestEdge(const Polygon2D& polygon, const PolygonTriangulation& triangulation,
    const EdgeSet& edges)
{
    const double triangleArea =
        PolygonMeasurer::area(polygon) / static_cast<int>(RefinedTriangulator::DEFAULT_TRIANGLE_COUNT);
    const double desiredEdgeLength = java::Math::sqrt(4.0 * triangleArea / java::Math::sqrt(3.0));
    double longestEdge = 0.0;
    for (long i = 0; i < edges.size(); ++i) {
        const Vector2Dd& start = triangulation.getVertex(edges.get(i).start);
        const Vector2Dd& end = triangulation.getVertex(edges.get(i).end);
        longestEdge = java::Math::max(longestEdge, end.subtract(start).length());
    }
    EXPECT_LE(longestEdge, REFINED_MAXIMUM_EDGE * desiredEdgeLength * (1.0 + 1e-9))
        << "there is an edge longer than requested";
}

static void checkRefinement(const Polygon2D& polygon, const PolygonTriangulation& triangulation)
{
    const EdgeSet edges(triangulation);
    checkLongestEdge(polygon, triangulation, edges);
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

// Signed area of the parallelogram of a, b and c.
static double cross(const Vector2Dd& a, const Vector2Dd& b, const Vector2Dd& c)
{
    return (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
}

static bool isOnSegment(const Vector2Dd& point, const Vector2Dd& start, const Vector2Dd& end,
    double tolerance)
{
    const Vector2Dd direction = end.subtract(start);
    const double length = direction.length();
    if (length == 0.0) {
        return point.subtract(start).length() <= tolerance;
    }
    const Vector2Dd offset = point.subtract(start);
    const double along = (offset.x * direction.x + offset.y * direction.y) / length;
    return java::Math::abs(cross(start, end, point)) / length <= tolerance &&
        along >= -tolerance && along <= length + tolerance;
}

static bool isOnBoundary(const Polygon2D& polygon, const Vector2Dd& point, double tolerance)
{
    for (long i = 0; i < polygon.loops.size(); ++i) {
        const java::ArrayList<Vertex2D>& loop = polygon.loops.get(i)->vertices;
        for (long j = 0; j < loop.size(); ++j) {
            const Vertex2D& a = loop.get(j);
            const Vertex2D& b = loop.get((j + 1) % loop.size());
            if (isOnSegment(point, Vector2Dd(a.x, a.y), Vector2Dd(b.x, b.y), tolerance)) {
                return true;
            }
        }
    }
    return false;
}

static bool isInClosedDomain(const Polygon2D& polygon, const Vector2Dd& point, double tolerance)
{
    return PolygonMeasurer::contains(polygon, point.x, point.y) || isOnBoundary(polygon, point, tolerance);
}

// Length of the parts of the segment in the polygon or on its boundary: the segment is cut where
// it crosses the edges of the polygon, and the middle of each part is tested.
static double lengthInDomain(const Polygon2D& polygon, const Vector2Dd& start, const Vector2Dd& end,
    double tolerance)
{
    java::ArrayList<double> cuts;
    cuts.add(0.0);
    cuts.add(1.0);
    for (long i = 0; i < polygon.loops.size(); ++i) {
        const java::ArrayList<Vertex2D>& loop = polygon.loops.get(i)->vertices;
        for (long j = 0; j < loop.size(); ++j) {
            const Vector2Dd a(loop.get(j).x, loop.get(j).y);
            const Vector2Dd b(loop.get((j + 1) % loop.size()).x, loop.get((j + 1) % loop.size()).y);
            const double denominator = cross(Vector2Dd(), end.subtract(start), b.subtract(a));
            if (denominator != 0.0) {
                const double t = cross(Vector2Dd(), a.subtract(start), b.subtract(a)) / denominator;
                if (t > 0.0 && t < 1.0) {
                    cuts.add(t);
                }
            }
        }
    }
    cuts.sort(nullptr);
    const double length = end.subtract(start).length();
    double inside = 0.0;
    for (long i = 0; i + 1 < cuts.size(); ++i) {
        const double middle = (cuts.get(i) + cuts.get(i + 1)) / 2.0;
        const Vector2Dd point(start.x + middle * (end.x - start.x), start.y + middle * (end.y - start.y));
        if (isInClosedDomain(polygon, point, tolerance)) {
            inside += (cuts.get(i + 1) - cuts.get(i)) * length;
        }
    }
    return inside;
}

// Whether the interiors of the segments cross at one point, clearly.
static bool doCross(const Vector2Dd& a, const Vector2Dd& b, const Vector2Dd& p, const Vector2Dd& q,
    double tolerance)
{
    const double abLength = b.subtract(a).length();
    const double pqLength = q.subtract(p).length();
    const double ap = cross(a, b, p) / abLength;
    const double aq = cross(a, b, q) / abLength;
    const double pa = cross(p, q, a) / pqLength;
    const double pb = cross(p, q, b) / pqLength;
    return ((ap > tolerance && aq < -tolerance) || (ap < -tolerance && aq > tolerance)) &&
        ((pa > tolerance && pb < -tolerance) || (pa < -tolerance && pb > tolerance));
}

static void checkConstraintVertex(const Polygon2D& polygon, const PolygonTriangulation& triangulation,
    const Vector2Dd& position, int vertex, double tolerance)
{
    if (isInClosedDomain(polygon, position, tolerance)) {
        ASSERT_GE(vertex, 0) << "a constraint vertex in the polygon has no index";
        EXPECT_TRUE(triangulation.getVertex(vertex) == position) << "a constraint vertex has moved";
        bool isUsed = false;
        for (long triangle = 0; triangle < triangulation.getTriangleCount() && !isUsed; ++triangle) {
            for (int corner = 0; corner < 3; ++corner) {
                isUsed = isUsed || triangulation.getTriangleVertexIndex(triangle, corner) == vertex;
            }
        }
        EXPECT_TRUE(isUsed) << "a constraint vertex is not a vertex of the triangles";
    }
    else if (!isOnBoundary(polygon, position, 1e3 * tolerance)) {
        EXPECT_EQ(-1, vertex) << "a constraint vertex outside of the polygon has an index";
    }
}

static void checkConstraints(const Polygon2D& polygon, const TriangulationConstraints& constraints,
    const PolygonTriangulation& triangulation)
{
    const BoundingBox2D box = PolygonMeasurer::boundingBox(polygon);
    const double tolerance = ON_SEGMENT_TOLERANCE * java::Math::max(box.width(), box.height());

    for (int i = 0; i < constraints.getPointCount(); ++i) {
        checkConstraintVertex(polygon, triangulation, constraints.getPoint(i),
            triangulation.getPointVertexIndex(i), tolerance);
    }
    for (int i = 0; i < constraints.getSegmentCount(); ++i) {
        for (int end = 0; end < 2; ++end) {
            checkConstraintVertex(polygon, triangulation, constraints.getSegmentVertex(i, end),
                triangulation.getSegmentVertexIndex(i, end), tolerance);
        }
    }

    // Each edge, once, with the segment that it reports
    java::TreeMap<TriangulationEdge, int> edges;
    for (long triangle = 0; triangle < triangulation.getTriangleCount(); ++triangle) {
        for (int corner = 0; corner < 3; ++corner) {
            const int a = triangulation.getTriangleVertexIndex(triangle, corner);
            const int b = triangulation.getTriangleVertexIndex(triangle, (corner + 1) % 3);
            const int segment = triangulation.getTriangleEdgeSegment(triangle, corner);
            edges.put(TriangulationEdge{java::Math::min(a, b), java::Math::max(a, b)}, segment);
            if (segment >= 0) {
                EXPECT_TRUE(isOnSegment(triangulation.getVertex(a), constraints.getSegmentStart(segment),
                    constraints.getSegmentEnd(segment), tolerance) &&
                    isOnSegment(triangulation.getVertex(b), constraints.getSegmentStart(segment),
                    constraints.getSegmentEnd(segment), tolerance))
                    << "an edge is not on the segment that it reports";
            }
        }
    }

    for (int i = 0; i < constraints.getSegmentCount(); ++i) {
        const Vector2Dd& start = constraints.getSegmentStart(i);
        const Vector2Dd& end = constraints.getSegmentEnd(i);
        double covered = 0.0;
        const java::ArrayList<int> segments = edges.values();
        long k = 0;
        const java::TreeSet<TriangulationEdge> keys = edges.keySet();
        for (java::Iterator<TriangulationEdge> iterator = keys.iterator(); iterator.hasNext();) {
            const TriangulationEdge edge = iterator.next();
            const Vector2Dd& a = triangulation.getVertex(edge.start);
            const Vector2Dd& b = triangulation.getVertex(edge.end);
            const int segment = segments.get(k++);
            if (segment >= 0 && isOnSegment(a, start, end, tolerance) &&
                    isOnSegment(b, start, end, tolerance)) {
                covered += b.subtract(a).length();
            }
        }
        EXPECT_NEAR(lengthInDomain(polygon, start, end, tolerance), covered, 1e3 * tolerance)
            << "segment " << i << " is not covered by constrained edges";

        if (start == end) {
            continue;
        }
        for (long triangle = 0; triangle < triangulation.getTriangleCount(); ++triangle) {
            for (int corner = 0; corner < 3; ++corner) {
                EXPECT_FALSE(doCross(triangulation.getTriangleVertex(triangle, corner),
                    triangulation.getTriangleVertex(triangle, (corner + 1) % 3), start, end, tolerance))
                    << "triangle " << triangle << " crosses segment " << i;
            }
        }
    }
}

// The circle of each triangle does not have inside the opposite vertex of a neighbor, unless
// the edge between them is on the boundary or on a constraint.
static void checkLocallyDelaunay(const Polygon2D&, const TriangulationConstraints&,
    const PolygonTriangulation& triangulation)
{
    java::TreeMap<TriangulationEdge, int> opposite;
    for (long triangle = 0; triangle < triangulation.getTriangleCount(); ++triangle) {
        for (int corner = 0; corner < 3; ++corner) {
            opposite.put(TriangulationEdge{triangulation.getTriangleVertexIndex(triangle, corner),
                triangulation.getTriangleVertexIndex(triangle, (corner + 1) % 3)},
                triangulation.getTriangleVertexIndex(triangle, (corner + 2) % 3));
        }
    }
    for (long triangle = 0; triangle < triangulation.getTriangleCount(); ++triangle) {
        for (int corner = 0; corner < 3; ++corner) {
            if (triangulation.isTriangleEdgeOnBoundary(triangle, corner) ||
                    triangulation.getTriangleEdgeSegment(triangle, corner) >= 0) {
                continue;
            }
            const int a = triangulation.getTriangleVertexIndex(triangle, corner);
            const int b = triangulation.getTriangleVertexIndex(triangle, (corner + 1) % 3);
            const Vector2Dd& pa = triangulation.getVertex(a);
            const Vector2Dd& pb = triangulation.getVertex(b);
            const Vector2Dd& pc = triangulation.getVertex(triangulation.getTriangleVertexIndex(triangle, (corner + 2) % 3));
            const Vector2Dd& pd = triangulation.getVertex(*opposite.get(TriangulationEdge{b, a}));
            // In-circle determinant, relative to the size of the triangles
            const double adx = pa.x - pd.x;
            const double ady = pa.y - pd.y;
            const double bdx = pb.x - pd.x;
            const double bdy = pb.y - pd.y;
            const double cdx = pc.x - pd.x;
            const double cdy = pc.y - pd.y;
            const double determinant = (adx * adx + ady * ady) * (bdx * cdy - cdx * bdy) -
                (bdx * bdx + bdy * bdy) * (adx * cdy - cdx * ady) +
                (cdx * cdx + cdy * cdy) * (adx * bdy - bdx * ady);
            const double scale = java::Math::max(adx * adx + ady * ady,
                java::Math::max(bdx * bdx + bdy * bdy, cdx * cdx + cdy * cdy));
            EXPECT_LE(determinant, 1e-9 * scale * scale) << "edge of triangle " << triangle
                << " is not locally Delaunay";
        }
    }
}

// Smallest angle, in degrees, between edges on the boundary or on a constraint that share a vertex.
static double smallestInputAngle(const PolygonTriangulation& triangulation)
{
    const double pi = java::Math::PI;
    java::ArrayList<java::ArrayList<double>> directions;
    for (long i = 0; i < triangulation.getVertexCount(); ++i) {
        directions.add(java::ArrayList<double>());
    }
    java::TreeSet<TriangulationEdge> edges;
    for (long triangle = 0; triangle < triangulation.getTriangleCount(); ++triangle) {
        for (int corner = 0; corner < 3; ++corner) {
            const int a = triangulation.getTriangleVertexIndex(triangle, corner);
            const int b = triangulation.getTriangleVertexIndex(triangle, (corner + 1) % 3);
            if ((triangulation.isTriangleEdgeOnBoundary(triangle, corner) ||
                    triangulation.getTriangleEdgeSegment(triangle, corner) >= 0) &&
                    edges.add(TriangulationEdge{java::Math::min(a, b), java::Math::max(a, b)})) {
                const Vector2Dd vector = triangulation.getVertex(b).subtract(triangulation.getVertex(a));
                const double direction = std::atan2(vector.y, vector.x);
                directions.get(a).add(direction);
                directions.get(b).add(direction > 0.0 ? direction - pi : direction + pi);
            }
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

// The guarantees of the refinement, with the constraints as part of the input.
static void checkConstrainedRefinement(const Polygon2D& polygon, const TriangulationConstraints&,
    const PolygonTriangulation& triangulation)
{
    checkLongestEdge(polygon, triangulation, EdgeSet(triangulation));
    if (smallestInputAngle(triangulation) >= REFINED_SAFE_INPUT_ANGLE) {
        EXPECT_GE(smallestAngle(triangulation), REFINED_MINIMUM_ANGLE)
            << "there is an angle below the guaranteed minimum";
    }
}

// The constraint points are vertices of the result at their positions, that checkConstraints
// verifies: there is nothing else that may have moved.
typedef void (*ConstrainedTriangulationCheck)(const Polygon2D&, const TriangulationConstraints&,
    const PolygonTriangulation&);

static void checkConstraintExamples(const PolygonTriangulator& triangulator, const java::String& method,
    ConstrainedTriangulationCheck check = nullptr)
{
    const java::ArrayList<java::String> names = PolygonTestFiles::names();
    const java::ArrayList<java::String> exclusions = PolygonTestFiles::constraintExclusions(method);
    long constrained = 0;
    for (long i = 0; i < names.size(); ++i) {
        Polygon2D polygon;
        TriangulationConstraints constraints;
        ASSERT_TRUE(PolygonTestFiles::read(names.get(i), polygon, constraints));
        if (constraints.isEmpty()) {
            continue;
        }
        ++constrained;
        if (exclusions.contains(names.get(i))) {
            continue;
        }
        SCOPED_TRACE(names.get(i).c_str());
        const PolygonTriangulation triangulation = triangulator.triangulate(polygon, constraints);
        checkCoverage(polygon, triangulation, EdgeSet(triangulation));
        checkConstraints(polygon, constraints, triangulation);
        if (check != nullptr) {
            check(polygon, constraints, triangulation);
        }
    }
    EXPECT_GE(constrained, MINIMUM_NUMBER_OF_CONSTRAINT_EXAMPLES);
}

// Without constraints, both entry points give the same vertices and triangles.
static void checkEmptyConstraints(const PolygonTriangulator& triangulator,
    const java::ArrayList<java::String>& exclusions)
{
    const java::ArrayList<java::String> names = PolygonTestFiles::names();
    for (long i = 0; i < names.size(); ++i) {
        if (exclusions.contains(names.get(i))) {
            continue;
        }
        SCOPED_TRACE(names.get(i).c_str());
        Polygon2D polygon;
        ASSERT_TRUE(PolygonTestFiles::read(names.get(i), polygon));
        const PolygonTriangulation expected = triangulator.triangulate(polygon);
        const PolygonTriangulation result = triangulator.triangulate(polygon, TriangulationConstraints());
        ASSERT_EQ(expected.getVertexCount(), result.getVertexCount());
        ASSERT_EQ(expected.getTriangleCount(), result.getTriangleCount());
        for (long j = 0; j < expected.getVertexCount(); ++j) {
            EXPECT_TRUE(expected.getVertex(j) == result.getVertex(j));
        }
        for (long j = 0; j < expected.getTriangleCount(); ++j) {
            for (int corner = 0; corner < 3; ++corner) {
                EXPECT_EQ(expected.getTriangleVertexIndex(j, corner), result.getTriangleVertexIndex(j, corner));
            }
        }
    }
}

TEST(PolygonTriangulatorTest, ConstraintVerticesFollowTheOnesOfThePolygon)
{
    // 1. Arrange
    Polygon2D polygon;
    addSquare(polygon, 0.0, 4.0, false);
    TriangulationConstraints constraints;
    const int crossing = constraints.addSegment(-1.0, 2.0, 5.0, 2.0);
    const int inside = constraints.addSegment(1.0, 1.0, 0.0, 0.0);
    const int point = constraints.addPoint(3.0, 3.0);
    const int outside = constraints.addPoint(9.0, 9.0);

    // Action
    const PolygonTriangulation triangulation = DelaunayTriangulator().triangulate(polygon, constraints);

    // Assert
    EXPECT_EQ(4, triangulation.getInputVertexCount());
    EXPECT_EQ(2, triangulation.getConstraintVertexCount());
    EXPECT_EQ(-1, triangulation.getSegmentVertexIndex(crossing, 0));
    EXPECT_EQ(-1, triangulation.getSegmentVertexIndex(crossing, 1));
    EXPECT_EQ(4, triangulation.getSegmentVertexIndex(inside, 0));
    EXPECT_EQ(0, triangulation.getSegmentVertexIndex(inside, 1));
    EXPECT_EQ(5, triangulation.getPointVertexIndex(point));
    EXPECT_EQ(-1, triangulation.getPointVertexIndex(outside));
    EXPECT_EQ(8, triangulation.getVertexCount());
}

TEST(PolygonTriangulatorTest, monotoneDecompositionWithConstraints)
{
    // Action / Assert
    checkConstraintExamples(MonotoneDecompositionTriangulator(), "monotone");
    checkEmptyConstraints(MonotoneDecompositionTriangulator(), PolygonTestFiles::monotoneExclusions());
}

TEST(PolygonTriangulatorTest, earClippingWithConstraints)
{
    // Action / Assert
    checkConstraintExamples(EarClippingTriangulator(), "earclipping");
    checkEmptyConstraints(EarClippingTriangulator(), PolygonTestFiles::monotoneExclusions());
}

TEST(PolygonTriangulatorTest, delaunayWithConstraints)
{
    // Action / Assert
    checkConstraintExamples(DelaunayTriangulator(), "delaunay", checkLocallyDelaunay);
    checkEmptyConstraints(DelaunayTriangulator(), java::ArrayList<java::String>());
}

TEST(PolygonTriangulatorTest, conformingWithConstraints)
{
    // Action / Assert
    checkConstraintExamples(ConformingTriangulator(), "conforming");
    checkEmptyConstraints(ConformingTriangulator(), java::ArrayList<java::String>());
}

TEST(PolygonTriangulatorTest, gabrielWithConstraints)
{
    // Action / Assert
    checkConstraintExamples(GabrielTriangulator(), "gabriel");
    checkEmptyConstraints(GabrielTriangulator(), java::ArrayList<java::String>());
}

TEST(PolygonTriangulatorTest, delaunayRefinementWithConstraints)
{
    // Action / Assert
    checkConstraintExamples(RefinedTriangulator(), "refined", checkConstrainedRefinement);
    checkEmptyConstraints(RefinedTriangulator(), java::ArrayList<java::String>());
}

TEST(PolygonTriangulatorTest, centroidalVoronoiWithConstraints)
{
    // Action / Assert
    checkConstraintExamples(OptimizedTriangulator(), "optimized");
    checkEmptyConstraints(OptimizedTriangulator(), java::ArrayList<java::String>());
}
