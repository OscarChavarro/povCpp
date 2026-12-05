#include <gtest/gtest.h>

#include <cmath>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/render/CurvedArrowOverPlaneBuilder.h"

/*
C++ counterpart of Java's `CurvedArrowOverPlaneBuilderTest`.
*/
namespace {
const double EPS = 1.0e-9;
const int SEGMENTS = CurvedArrowOverPlaneBuilder::SEGMENTS;
}

TEST(CurvedArrowOverPlaneBuilderTest, given_curveFunctions_when_evaluated_then_areAHalfSineAndItsSlope)
{
    // Action / Assert
    EXPECT_NEAR(CurvedArrowOverPlaneBuilder::curveFactor(0, 10, 0.1), 0.0, EPS);
    EXPECT_NEAR(CurvedArrowOverPlaneBuilder::curveFactor(5, 10, 0.1), 1.0, EPS);
    EXPECT_NEAR(CurvedArrowOverPlaneBuilder::curveSlope(0, 10, 0.1), 0.1 * M_PI, EPS);
    EXPECT_NEAR(CurvedArrowOverPlaneBuilder::curveSlope(5, 10, 0.1), 0.0, EPS);
}

TEST(CurvedArrowOverPlaneBuilderTest, given_arrowOverPlane_when_built_then_bodyIsCurvedInThePlaneAndHeadHasTwoSegments)
{
    // 1. Arrange
    Vector3Dd start(0, 0, 0);
    Vector3Dd end(10, 0, 0);
    Vector3Dd normal(0, 0, 1);

    // Action
    java::ArrayList<Vector3Dd> segments =
        CurvedArrowOverPlaneBuilder::buildSegments(start, end, normal, 1.0,
                                                   0.8, 0.1);

    // Assert
    ASSERT_EQ(segments.size(), 2 * (SEGMENTS + 2));
    EXPECT_LT(Vector3Dd::distance(segments.get(0), start), EPS);
    // Connected body, in the plane z = 0, curved to -Y (x cross z)
    for ( int i = 0; i < 2 * SEGMENTS; i++ ) {
        EXPECT_NEAR(segments.get(i).z(), 0.0, EPS);
        EXPECT_LE(segments.get(i).y(), EPS);
    }
    for ( int i = 1; i + 1 < 2 * SEGMENTS; i += 2 ) {
        EXPECT_LT(Vector3Dd::distance(segments.get(i), segments.get(i + 1)),
                  EPS);
    }
    // The body ends at 80% of the line, where the head starts
    Vector3Dd tip = segments.get(2 * SEGMENTS - 1);
    EXPECT_NEAR(tip.x(), 8.0, EPS);
    EXPECT_LT(Vector3Dd::distance(segments.get(2 * SEGMENTS), tip), EPS);
}

TEST(CurvedArrowOverPlaneBuilderTest, given_degenerateCases_when_built_then_straightLineOrNothing)
{
    // 1. Arrange
    Vector3Dd start(0, 0, 0);
    Vector3Dd end(0, 0, 5);

    // Action
    // The plane normal is along the line: no side to curve to
    java::ArrayList<Vector3Dd> straight =
        CurvedArrowOverPlaneBuilder::buildSegments(start, end,
            Vector3Dd(0, 0, 1), 1.0, 0.8, 0.1);
    java::ArrayList<Vector3Dd> none =
        CurvedArrowOverPlaneBuilder::buildSegments(start, start,
            Vector3Dd(0, 0, 1), 1.0, 0.8, 0.1);

    // Assert
    ASSERT_EQ(straight.size(), 2);
    EXPECT_LT(Vector3Dd::distance(straight.get(0), start), EPS);
    EXPECT_LT(Vector3Dd::distance(straight.get(1), end), EPS);
    EXPECT_EQ(none.size(), 0);
}
