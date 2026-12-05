#include <gtest/gtest.h>
#include "vsdk/toolkit/processing/ComputationalGeometry.h"

// The line is infinite, so the nearest point may be out of the two given ones
TEST(ComputationalGeometryTest, LineIsInfinite) {
    // 1. Arrange
    const Vector3Dd start(1, 1, 0);
    const Vector3Dd end(5, 1, 0);

    // Action
    const double beyond = ComputationalGeometry::lineToPointDistance(
        start, end, Vector3Dd(100, 4, 4));
    const double before = ComputationalGeometry::lineToPointDistance(
        start, end, Vector3Dd(0, 1, 2));
    const double between = ComputationalGeometry::lineToPointDistance(
        start, end, Vector3Dd(3, 1, 2));
    const int inLine = ComputationalGeometry::lineContainmentTest(
        start, end, Vector3Dd(9, 1, 0), 0.01);
    const int inSegment = ComputationalGeometry::lineSegmentContainmentTest(
        start, end, Vector3Dd(9, 1, 0), 0.01);

    // Assert
    EXPECT_NEAR(beyond, 5.0, 1.0e-12);
    EXPECT_NEAR(before, 2.0, 1.0e-12);
    EXPECT_NEAR(between, 2.0, 1.0e-12);
    EXPECT_EQ(inLine, 0);
    EXPECT_EQ(inSegment, -1);
}
