#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/linealAlgebra/Vector4Dd.h"
#include "vsdk/toolkit/render/HomogeneousClipper.h"

/*
C++ counterpart of Java's `HomogeneousClipperTest`.
*/
namespace {
const double EPS = 1.0e-9;
}

TEST(HomogeneousClipperTest, given_points_when_tested_then_onlyThoseInsideTheVolumeAreContained)
{
    // 1. Arrange
    Vector4Dd inside(0.5, -0.5, 0.2, 1.0);
    Vector4Dd border(2.0, 2.0, -2.0, 2.0);
    Vector4Dd outside(1.5, 0.0, 0.0, 1.0);
    Vector4Dd behind(0.0, 0.0, 0.5, -1.0);

    // Action / Assert
    EXPECT_TRUE(HomogeneousClipper::contains(inside));
    EXPECT_TRUE(HomogeneousClipper::contains(border));
    EXPECT_FALSE(HomogeneousClipper::contains(outside));
    EXPECT_FALSE(HomogeneousClipper::contains(behind));
}

TEST(HomogeneousClipperTest, given_segmentInside_when_clipped_then_isKept)
{
    // 1. Arrange
    Vector4Dd a(-0.5, 0.0, 0.0, 1.0);
    Vector4Dd b(0.5, 0.5, 0.5, 1.0);
    Vector4Dd c0;
    Vector4Dd c1;

    // Action
    bool kept = HomogeneousClipper::clipSegment(a, b, c0, c1);

    // Assert
    ASSERT_TRUE(kept);
    EXPECT_TRUE(c0.epsilonEquals(a, EPS));
    EXPECT_TRUE(c1.epsilonEquals(b, EPS));
}

TEST(HomogeneousClipperTest, given_segmentCrossingTwoSides_when_clipped_then_endsAreOnTheBorders)
{
    // 1. Arrange
    Vector4Dd a(-3.0, 0.0, 0.0, 1.0);
    Vector4Dd b(3.0, 0.0, 0.0, 1.0);
    Vector4Dd c0;
    Vector4Dd c1;

    // Action
    bool kept = HomogeneousClipper::clipSegment(a, b, c0, c1);

    // Assert
    ASSERT_TRUE(kept);
    EXPECT_NEAR(c0.dividedByW().x(), -1.0, EPS);
    EXPECT_NEAR(c1.dividedByW().x(), 1.0, EPS);
}

TEST(HomogeneousClipperTest, given_segmentOutsideOrBehind_when_clipped_then_nothingIsLeft)
{
    // 1. Arrange
    Vector4Dd a(2.0, 0.0, 0.0, 1.0);
    Vector4Dd b(3.0, 0.5, 0.0, 1.0);
    Vector4Dd c(0.0, 0.0, 0.0, -1.0);
    Vector4Dd d(0.1, 0.0, 0.0, -2.0);
    Vector4Dd c0;
    Vector4Dd c1;

    // Action / Assert
    EXPECT_FALSE(HomogeneousClipper::clipSegment(a, b, c0, c1));
    EXPECT_FALSE(HomogeneousClipper::clipSegment(c, d, c0, c1));
}

TEST(HomogeneousClipperTest, given_segmentFromBehindTheViewer_when_clipped_then_keepsTheVisiblePart)
{
    // 1. Arrange
    // From a point behind the viewer (w < 0) to one inside the volume
    Vector4Dd behind(0.0, 0.0, -3.0, -1.0);
    Vector4Dd inside(0.0, 0.0, 0.5, 1.0);
    Vector4Dd c0;
    Vector4Dd c1;

    // Action
    bool kept = HomogeneousClipper::clipSegment(behind, inside, c0, c1);

    // Assert
    ASSERT_TRUE(kept);
    EXPECT_TRUE(HomogeneousClipper::contains(c0));
    EXPECT_GT(c0.w(), 0.0);
    EXPECT_NEAR(c0.dividedByW().z(), -1.0, EPS);
}

TEST(HomogeneousClipperTest, given_triangleOverACorner_when_clipped_then_onlyItsInsidePartIsLeft)
{
    // 1. Arrange
    java::ArrayList<Vector4Dd> triangle;
    triangle.add(Vector4Dd(0.0, 0.0, 0.0, 1.0));
    triangle.add(Vector4Dd(3.0, 0.0, 0.0, 1.0));
    triangle.add(Vector4Dd(0.0, 3.0, 0.0, 1.0));

    // Action
    java::ArrayList<Vector4Dd> clipped =
        HomogeneousClipper::clipPolygon(triangle);

    // Assert
    // The triangle minus the parts beyond x = 1 and y = 1: a quad
    // (0,0) (1,0) (1,1) (0,1)
    ASSERT_EQ(clipped.size(), 4);
    for ( long i = 0; i < clipped.size(); i++ ) {
        EXPECT_TRUE(HomogeneousClipper::contains(clipped.get(i)));
    }
}

TEST(HomogeneousClipperTest, given_polygonOutside_when_clipped_then_isEmpty)
{
    // 1. Arrange
    java::ArrayList<Vector4Dd> triangle;
    triangle.add(Vector4Dd(2.0, 2.0, 0.0, 1.0));
    triangle.add(Vector4Dd(3.0, 2.0, 0.0, 1.0));
    triangle.add(Vector4Dd(2.0, 3.0, 0.0, 1.0));

    // Action
    java::ArrayList<Vector4Dd> clipped =
        HomogeneousClipper::clipPolygon(triangle);

    // Assert
    EXPECT_EQ(clipped.size(), 0);
}
