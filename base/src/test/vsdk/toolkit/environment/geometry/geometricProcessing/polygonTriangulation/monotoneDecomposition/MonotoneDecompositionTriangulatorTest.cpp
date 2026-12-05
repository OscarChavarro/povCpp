#include <cmath>
#include <gtest/gtest.h>
#include "vsdk/toolkit/common/VSDKFatalException.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/PolygonTriangulation.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/monotoneDecomposition/MonotoneDecompositionTriangulator.h"
#include "vsdk/toolkit/environment/geometry/surface/polygon/Polygon2D.h"

// Polygons with many holes, with many vertices, of any size and with their
// contours in any direction.

// Pseudorandom number from 0 to 1, the same in every port.
static double nextRandom(long &seed) {
    seed = (seed * 16807L) % 65521L;
    return (double)seed / 65521.0;
}

// Square with one triangular hole in each cell of a grid of unit cells.
// Returns its area.
static double buildSquareWithHoles(Polygon2D &polygon, int cells, long seed) {
    polygon.addVertex(0, 0);
    polygon.addVertex(cells, 0);
    polygon.addVertex(cells, cells);
    polygon.addVertex(0, cells);
    double area = cells * cells;
    for ( int i = 0; i < cells; i++ ) {
        for ( int j = 0; j < cells; j++ ) {
            const double x0 = i + 0.1 + 0.2*nextRandom(seed);
            const double y0 = j + 0.1 + 0.2*nextRandom(seed);
            const double x1 = i + 0.7 + 0.2*nextRandom(seed);
            const double y1 = j + 0.1 + 0.8*nextRandom(seed);
            const double x2 = i + 0.1 + 0.8*nextRandom(seed);
            const double y2 = j + 0.91 + 0.05*nextRandom(seed);
            polygon.nextLoop();
            polygon.addVertex(x0, y0);
            polygon.addVertex(x1, y1);
            polygon.addVertex(x2, y2);
            area -= fabs((x1 - x0)*(y2 - y0) - (y1 - y0)*(x2 - x0)) / 2.0;
        }
    }
    return area;
}

TEST(MonotoneDecompositionTriangulatorTest, CoversSquaresWithManyHoles) {
    static const int CELLS[6] = {1, 2, 3, 4, 6, 9};
    for ( int k = 0; k < 6; k++ ) {
        for ( int example = 1; example <= 10; example++ ) {
            // 1. Arrange
            const int holes = CELLS[k] * CELLS[k];
            Polygon2D polygon;
            const double expectedArea = buildSquareWithHoles(
                polygon, CELLS[k], 100L*CELLS[k] + example);
            MonotoneDecompositionTriangulator triangulator;

            // Action
            const PolygonTriangulation result = triangulator.triangulate(polygon);

            // Assert
            double area = 0.0;
            for ( int i = 0; i < result.getTriangleCount(); i++ ) {
                EXPECT_GT(result.computeSignedArea(i), 0.0);
                area += result.computeSignedArea(i);
            }
            EXPECT_NEAR(expectedArea, area, 1.0e-9);
            EXPECT_EQ(4 + 3*holes + 2*holes - 2, result.getTriangleCount());
        }
    }
}

static const double PI_VALUE = 3.14159265358979323846;

// Triangulates a star with a hole of the same shape, and checks the result.
static void checkStarWithHole(int contourSize, double size,
    bool isOuterClockwise, bool isHoleClockwise) {
    // 1. Arrange
    Polygon2D polygon;
    double expectedArea = 0.0;
    for ( int contour = 0; contour < 2; contour++ ) {
        const double factor = contour == 0 ? 1.0 : 0.5;
        const bool isClockwise = contour == 0 ? isOuterClockwise : isHoleClockwise;
        if ( contour > 0 ) {
            polygon.nextLoop();
        }
        for ( int i = 0; i < contourSize; i++ ) {
            const int k = isClockwise ? contourSize - 1 - i : i;
            const double angle = 2.0*PI_VALUE*k/contourSize;
            const double radius = factor*size*(0.6 + 0.4*((k*37) % 101)/101.0);
            const int next = (k + 1) % contourSize;
            const double nextRadius = factor*size*(0.6 + 0.4*((next*37) % 101)/101.0);
            polygon.addVertex(radius*cos(angle), radius*sin(angle));
            expectedArea += (contour == 0 ? 0.5 : -0.5)*radius*nextRadius*
                sin(2.0*PI_VALUE/contourSize);
        }
    }
    MonotoneDecompositionTriangulator triangulator;

    // Action
    const PolygonTriangulation result = triangulator.triangulate(polygon);

    // Assert
    double area = 0.0;
    for ( int i = 0; i < result.getTriangleCount(); i++ ) {
        EXPECT_GT(result.computeSignedArea(i), 0.0);
        area += result.computeSignedArea(i);
    }
    EXPECT_NEAR(1.0, area/expectedArea, 1.0e-9);
    EXPECT_EQ(2*contourSize, result.getTriangleCount());
}

TEST(MonotoneDecompositionTriangulatorTest, CoversContoursInAnyDirection) {
    static const int SIZES[5] = {50, 100, 101, 300, 800};
    for ( int i = 0; i < 5; i++ ) {
        checkStarWithHole(SIZES[i], 10.0, false, false);
        checkStarWithHole(SIZES[i], 10.0, false, true);
        checkStarWithHole(SIZES[i], 10.0, true, false);
        checkStarWithHole(SIZES[i], 10.0, true, true);
    }
}

TEST(MonotoneDecompositionTriangulatorTest, CoversPolygonsOfAnySize) {
    checkStarWithHole(20, 1.0e-9, false, true);
    checkStarWithHole(20, 1.0e-4, false, true);
    checkStarWithHole(20, 1.0, false, true);
    checkStarWithHole(20, 1.0e4, false, true);
    checkStarWithHole(20, 1.0e12, false, true);
}

TEST(MonotoneDecompositionTriangulatorTest, CoversIslandInAHole) {
    // 1. Arrange
    Polygon2D polygon;
    for ( int contour = 0; contour < 3; contour++ ) {
        if ( contour > 0 ) {
            polygon.nextLoop();
        }
        polygon.addVertex(contour, contour);
        polygon.addVertex(10 - contour, contour);
        polygon.addVertex(10 - contour, 10 - contour);
        polygon.addVertex(contour, 10 - contour);
    }
    MonotoneDecompositionTriangulator triangulator;

    // Action
    const PolygonTriangulation result = triangulator.triangulate(polygon);

    // Assert
    double area = 0.0;
    for ( int i = 0; i < result.getTriangleCount(); i++ ) {
        EXPECT_GT(result.computeSignedArea(i), 0.0);
        area += result.computeSignedArea(i);
    }
    EXPECT_NEAR(100.0 - 64.0 + 36.0, area, 1.0e-9);
    EXPECT_EQ(8 + 2, result.getTriangleCount());
}

TEST(MonotoneDecompositionTriangulatorTest, RejectsContourThatCrossesItself) {
    // 1. Arrange
    Polygon2D polygon;
    polygon.addVertex(0, 0);
    polygon.addVertex(4, 4);
    polygon.addVertex(4, 0);
    polygon.addVertex(0, 3);
    MonotoneDecompositionTriangulator triangulator;

    // Action / Assert
    EXPECT_THROW(triangulator.triangulate(polygon), VSDKFatalException);
}

// A contour of this size is too much for a recursive visit of the trapezoids.
TEST(MonotoneDecompositionTriangulatorTest, CoversPolygonWithManyVertices) {
    // 1. Arrange
    const int n = 100000;
    Polygon2D polygon;
    for ( int i = 0; i < n; i++ ) {
        polygon.addVertex(10.0*cos(i*2.0*PI_VALUE/n), 10.0*sin(i*2.0*PI_VALUE/n));
    }
    const double expectedArea = 50.0*n*sin(2.0*PI_VALUE/n);
    MonotoneDecompositionTriangulator triangulator;

    // Action
    const PolygonTriangulation result = triangulator.triangulate(polygon);

    // Assert
    double area = 0.0;
    for ( int i = 0; i < result.getTriangleCount(); i++ ) {
        area += result.computeSignedArea(i);
    }
    EXPECT_NEAR(1.0, area/expectedArea, 1.0e-9);
    EXPECT_EQ(n - 2, result.getTriangleCount());
}

// The order of the vertices is exact, without a tolerance in y.
TEST(MonotoneDecompositionTriangulatorTest, CoversVeryFlatPolygons) {
    static const double HEIGHTS[4] = {1.0, 1.0e-9, 1.0e-10, 1.0e-11};
    const int n = 12;
    for ( int k = 0; k < 4; k++ ) {
        // 1. Arrange
        const double height = HEIGHTS[k];
        Polygon2D polygon;
        int i;
        for ( i = 0; i < n; i++ ) {
            polygon.addVertex(i, (i % 2)*5*height);
        }
        for ( i = n - 1; i >= 0; i-- ) {
            polygon.addVertex(i, ((i % 2)*5 + 1)*height);
        }
        MonotoneDecompositionTriangulator triangulator;

        // Action
        const PolygonTriangulation result = triangulator.triangulate(polygon);

        // Assert
        double area = 0.0;
        for ( i = 0; i < result.getTriangleCount(); i++ ) {
            EXPECT_GT(result.computeSignedArea(i), 0.0);
            area += result.computeSignedArea(i);
        }
        EXPECT_NEAR(n - 1.0, area/height, 1.0e-9);
        EXPECT_EQ(2*n - 2, result.getTriangleCount());
    }
}
