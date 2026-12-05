#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/MeshNormalLines.h"

/*
C++ counterpart of Java's `MeshNormalLinesTest`.
*/
namespace {

const double EPS = 1.0e-5;

/// A triangle on the plane z = 1, clockwise seen from +z
java::ArrayList<float> positions()
{
    const float values[] = { 0, 0, 1,   0, 1, 1,   1, 0, 1 };
    java::ArrayList<float> list;
    for ( float v : values ) {
        list.add(v);
    }
    return list;
}

java::ArrayList<float> normals()
{
    const float values[] = { 0, 0, 1,   0, 0, 1,   0, 0, 1 };
    java::ArrayList<float> list;
    for ( float v : values ) {
        list.add(v);
    }
    return list;
}

}

TEST(MeshNormalLinesTest, given_triangle_when_vertexNormalLinesBuilt_then_oneLinePerVertex)
{
    // 1. Arrange
    double size = 10;

    // Action
    java::ArrayList<float> lines = MeshNormalLines::buildVertexNormalLines(
        positions(), normals(), 3, size);

    // Assert
    ASSERT_EQ(lines.size(), 3 * 6);
    double epsilon = size * MeshNormalLines::NORMAL_START_EPSILON;
    double length = size * MeshNormalLines::VERTEX_NORMAL_SCALE;
    EXPECT_NEAR((double)lines.get(2), 1 + epsilon, EPS);
    EXPECT_NEAR((double)lines.get(5), 1 + epsilon + length, EPS);
    EXPECT_NEAR((double)lines.get(6), 0, EPS);
    EXPECT_NEAR((double)lines.get(7), 1, EPS);
}

TEST(MeshNormalLinesTest, given_triangleFacingTheOrigin_when_triangleNormalLinesBuilt_then_pointsAwayFromIt)
{
    // 1. Arrange
    double size = 10;

    // Action
    java::ArrayList<float> lines = MeshNormalLines::buildTriangleNormalLines(
        positions(), 3, size);

    // Assert
    ASSERT_EQ(lines.size(), 6);
    double epsilon = size * MeshNormalLines::NORMAL_START_EPSILON;
    double length = size * MeshNormalLines::TRIANGLE_NORMAL_SCALE;
    EXPECT_NEAR((double)lines.get(0), 1.0 / 3, EPS);
    EXPECT_NEAR((double)lines.get(1), 1.0 / 3, EPS);
    EXPECT_NEAR((double)lines.get(2), 1 + epsilon, EPS);
    EXPECT_NEAR((double)lines.get(5), 1 + epsilon + length, EPS);
}

TEST(MeshNormalLinesTest, given_color_when_uniformColorsBuilt_then_everyVertexHasIt)
{
    // 1. Arrange
    int vertexCount = 4;

    // Action
    java::ArrayList<float> colors = MeshNormalLines::buildUniformColors(
        vertexCount, MeshNormalLines::TRIANGLE_NORMAL_COLOR);

    // Assert
    const float expected[] = { 0, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1 };
    ASSERT_EQ(colors.size(), 12);
    for ( int i = 0; i < 12; i++ ) {
        EXPECT_FLOAT_EQ(colors.get(i), expected[i]);
    }
}
