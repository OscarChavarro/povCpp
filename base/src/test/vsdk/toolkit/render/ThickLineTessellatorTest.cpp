#include <gtest/gtest.h>

#include <cfloat>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/render/ThickLineTessellator.h"

/*
C++ counterpart of Java's `ThickLineTessellatorTest`.
*/
namespace {
const double EPS = 1.0e-6;

java::ArrayList<float> listOf(const float* values, int n)
{
    java::ArrayList<float> list;
    for ( int i = 0; i < n; i++ ) {
        list.add(values[i]);
    }
    return list;
}
}

TEST(ThickLineTessellatorTest, given_horizontalSegment_when_tessellated_then_isARectangleOfTheWidth)
{
    // 1. Arrange
    float positionValues[] = {-0.5f, 0.0f, 0.25f, 0.5f, 0.0f, 0.25f};
    float colorValues[] = {1, 0, 0, 0, 0, 1};
    java::ArrayList<float> positions = listOf(positionValues, 6);
    java::ArrayList<float> colors = listOf(colorValues, 6);

    // Action
    // A width of 10 pixels in a viewport of 100 x 200 pixels
    ThickLineTessellator lines(Matrix4x4d::identityMatrix(), positions,
                               colors, 10.0, 100, 200);

    // Assert
    const java::ArrayList<float>& p = lines.getPositions();
    const java::ArrayList<float>& c = lines.getColors();
    ASSERT_EQ(p.size(), 18);
    ASSERT_EQ(c.size(), 18);
    double minY = DBL_MAX;
    double maxY = -DBL_MAX;
    for ( int i = 0; i < 6; i++ ) {
        if ( p.get(3*i + 1) < minY ) minY = p.get(3*i + 1);
        if ( p.get(3*i + 1) > maxY ) maxY = p.get(3*i + 1);
        EXPECT_NEAR((double)p.get(3*i + 2), 0.25, EPS);
        // Red at the start, blue at the end
        if ( p.get(3*i) < 0 ) {
            EXPECT_EQ(c.get(3*i), 1.0f);
        }
        else {
            EXPECT_EQ(c.get(3*i + 2), 1.0f);
        }
    }
    // 10 pixels are 0.1 units of the 2 units of the height of 200 pixels
    EXPECT_NEAR(maxY - minY, 0.1, EPS);
}

TEST(ThickLineTessellatorTest, given_segmentsOutsideOrDegenerate_when_tessellated_then_areSkipped)
{
    // 1. Arrange
    float positionValues[] = {
        2.0f, 2.0f, 0.0f,  3.0f, 2.0f, 0.0f,
        0.1f, 0.1f, 0.0f,  0.1f, 0.1f, 0.0f,
        -2.0f, 0.0f, 0.0f,  0.0f, 0.0f, 0.0f
    };
    float colorValues[18] = {0};
    java::ArrayList<float> positions = listOf(positionValues, 18);
    java::ArrayList<float> colors = listOf(colorValues, 18);

    // Action
    ThickLineTessellator lines(Matrix4x4d::identityMatrix(), positions,
                               colors, 3.0, 100, 100);

    // Assert
    // Only the third one, clipped at x = -1
    const java::ArrayList<float>& p = lines.getPositions();
    ASSERT_EQ(p.size(), 18);
    for ( int i = 0; i < 6; i++ ) {
        EXPECT_GE((double)p.get(3*i), -1.0 - EPS);
        EXPECT_LE((double)p.get(3*i), 0.0 + EPS);
    }
}
