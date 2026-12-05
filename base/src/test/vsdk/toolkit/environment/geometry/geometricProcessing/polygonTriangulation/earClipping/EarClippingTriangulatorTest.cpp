#include <cmath>
#include <gtest/gtest.h>
#include "vsdk/toolkit/common/VSDKFatalException.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/PolygonTriangulation.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/earClipping/EarClippingTriangulator.h"
#include "vsdk/toolkit/environment/geometry/surface/polygon/Polygon2D.h"

// Polygons with many holes: each hole is joined to the outer contour by a
// bridge, and a vertex may have several bridges.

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

TEST(EarClippingTriangulatorTest, CoversSquaresWithManyHoles) {
    static const int CELLS[6] = {1, 2, 3, 4, 6, 9};
    for ( int k = 0; k < 6; k++ ) {
        for ( int example = 1; example <= 10; example++ ) {
            // 1. Arrange
            const int holes = CELLS[k] * CELLS[k];
            Polygon2D polygon;
            const double expectedArea = buildSquareWithHoles(
                polygon, CELLS[k], 100L*CELLS[k] + example);
            EarClippingTriangulator triangulator;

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

TEST(EarClippingTriangulatorTest, AvoidsBridgesThroughOtherVertices) {
    // 1. Arrange
    // Holes with their vertices in the same horizontal lines
    Polygon2D polygon;
    polygon.addVertex(0, 0);
    polygon.addVertex(8, 0);
    polygon.addVertex(8, 2);
    polygon.addVertex(0, 2);
    for ( int hole = 0; hole < 4; hole++ ) {
        polygon.nextLoop();
        polygon.addVertex(2*hole + 0.5, 1);
        polygon.addVertex(2*hole + 1, 0.5);
        polygon.addVertex(2*hole + 1.5, 1);
        polygon.addVertex(2*hole + 1, 1.5);
    }
    EarClippingTriangulator triangulator;

    // Action
    const PolygonTriangulation result = triangulator.triangulate(polygon);

    // Assert
    double area = 0.0;
    for ( int i = 0; i < result.getTriangleCount(); i++ ) {
        EXPECT_GT(result.computeSignedArea(i), 0.0);
        area += result.computeSignedArea(i);
    }
    EXPECT_NEAR(14.0, area, 1.0e-9);
    EXPECT_EQ(20 + 8 - 2, result.getTriangleCount());
}

TEST(EarClippingTriangulatorTest, RejectsHoleThatCrossesTheOuterContour) {
    // 1. Arrange
    Polygon2D polygon;
    polygon.addVertex(0, 0);
    polygon.addVertex(4, 0);
    polygon.addVertex(4, 4);
    polygon.addVertex(0, 4);
    polygon.nextLoop();
    polygon.addVertex(3, 1);
    polygon.addVertex(5, 1);
    polygon.addVertex(5, 3);
    polygon.addVertex(3, 3);
    EarClippingTriangulator triangulator;

    // Action / Assert
    EXPECT_THROW(triangulator.triangulate(polygon), VSDKFatalException);
}
