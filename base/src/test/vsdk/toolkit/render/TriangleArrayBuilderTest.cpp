#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/render/TriangleArrayBuilder.h"

/*
C++ counterpart of Java's `TriangleArrayBuilderTest`.
*/
TEST(TriangleArrayBuilderTest, given_boundingBox_when_characteristicSize_then_isItsLongestAbsoluteSide)
{
    // Action and assert
    const double bounds[] = {4, -2, 5, -2, 1, 7};
    EXPECT_DOUBLE_EQ(TriangleArrayBuilder::characteristicSize(nullptr), 1.0);
    EXPECT_DOUBLE_EQ(TriangleArrayBuilder::characteristicSize(bounds), 6.0);
}

TEST(TriangleArrayBuilderTest, given_doubleSidedTriangle_when_builtTwice_then_backSidesReverseWindingEachTime)
{
    // 1. Arrange
    TriangleArrayBuilder builder(2, true);
    const Vector3Dd n(0, 0, 1);

    builder.addTriangle(Vector3Dd(0, 0, 0), n, 0, 0,
                        Vector3Dd(1, 0, 0), n, 1, 0,
                        Vector3Dd(0, 1, 0), n, 0, 1);
    builder.setDoubleSided(true);

    // Action
    TriangleArrayBuilder::TriangleArrays first = builder.buildArrays();
    TriangleArrayBuilder::TriangleArrays second = builder.buildArrays();
    builder.setDoubleSided(false);
    TriangleArrayBuilder::TriangleArrays single = builder.buildArrays();

    // Assert
    EXPECT_EQ(first.getVertexCount(), 6);
    EXPECT_EQ(second.getVertexCount(), 6);
    EXPECT_EQ(second.getFrontVertexCount(), 3);
    for ( int i = 0; i < 3; i++ ) {
        for ( int c = 0; c < 3; c++ ) {
            EXPECT_EQ(first.getPositions().get((3 + i) * 3 + c),
                      first.getPositions().get((2 - i) * 3 + c));
            EXPECT_EQ(first.getNormals().get((3 + i) * 3 + c),
                      -first.getNormals().get((2 - i) * 3 + c));
            EXPECT_EQ(first.getTangents().get((3 + i) * 3 + c),
                      -first.getTangents().get((2 - i) * 3 + c));
        }
    }
    EXPECT_EQ(single.getVertexCount(), 3);
    EXPECT_EQ(first.getCharacteristicSize(), 2.0);
}

TEST(TriangleArrayBuilderTest, given_frustumsAndDisks_when_built_then_haveTheExpectedTriangles)
{
    // 1. Arrange
    TriangleArrayBuilder builder(1, false);

    builder.addFrustum(0, 1, 0, 1, 4); // Degenerate profile
    builder.addFrustum(0, 1, 1, 0, 4); // Cone: one triangle per slice
    builder.addFrustum(0, 1, 1, 1, 4); // Cylinder: two per slice
    builder.addDisk(0, 0, 1, true, 4);
    builder.addDisk(0, 0, 1, false, 4);
    builder.addDisk(0, 0.5, 1, true, 4);
    builder.addDisk(0, 0.5, 1, false, 4);

    // Action
    TriangleArrayBuilder::TriangleArrays arrays = builder.buildArrays();

    // Assert
    EXPECT_EQ(arrays.getVertexCount(), 108);
    EXPECT_EQ(arrays.getFrontVertexCount(), arrays.getVertexCount());
    EXPECT_EQ(arrays.getTangents().size(), 0);
    EXPECT_EQ(arrays.getBiNormals().size(), 0);
    EXPECT_EQ(arrays.getUvs().size(), 108 * 2);
}

TEST(TriangleArrayBuilderTest, given_disks_when_built_then_theWindingMatchesTheNormal)
{
    for ( int ring = 0; ring < 2; ring++ ) {
        for ( int up = 0; up < 2; up++ ) {
            // 1. Arrange
            TriangleArrayBuilder builder(1, true);

            builder.addDisk(2, ring == 1 ? 0.5 : 0, 1, up == 1, 8);

            // Action
            TriangleArrayBuilder::TriangleArrays arrays = builder.buildArrays();

            // Assert
            const java::ArrayList<float>& p = arrays.getPositions();
            ASSERT_GT(arrays.getVertexCount(), 0);
            for ( int i = 0; i < arrays.getVertexCount(); i += 3 ) {
                float ax = p.get(3 * (i + 1)) - p.get(3 * i);
                float ay = p.get(3 * (i + 1) + 1) - p.get(3 * i + 1);
                float bx = p.get(3 * (i + 2)) - p.get(3 * i);
                float by = p.get(3 * (i + 2) + 1) - p.get(3 * i + 1);
                EXPECT_GT((ax * by - ay * bx) * (up == 1 ? 1 : -1), 0);
                EXPECT_EQ(arrays.getNormals().get(3 * i + 2), up == 1 ? 1.0f : -1.0f);
            }
        }
    }
}

TEST(TriangleArrayBuilderTest, given_geometryAddedAfterABuild_when_builtAgain_then_onlyTheFrontSidesAreKept)
{
    // 1. Arrange
    TriangleArrayBuilder builder(1, true);

    builder.setDoubleSided(true);
    builder.addDisk(0, 0, 1, true, 4);

    // Action
    TriangleArrayBuilder::TriangleArrays first = builder.buildArrays();
    builder.addDisk(1, 0, 1, true, 4);
    TriangleArrayBuilder::TriangleArrays second = builder.buildArrays();

    // Assert
    EXPECT_EQ(first.getFrontVertexCount(), 12);
    EXPECT_EQ(first.getVertexCount(), 24);
    EXPECT_EQ(second.getFrontVertexCount(), 24);
    EXPECT_EQ(second.getVertexCount(), 48);
}

TEST(TriangleArrayBuilderTest, given_frustumWithItsApexBelow_when_built_then_hasNoDegenerateTriangles)
{
    // 1. Arrange
    TriangleArrayBuilder builder(1, true);

    builder.addFrustum(0, 0, 1, 1, 8);

    // Action
    TriangleArrayBuilder::TriangleArrays arrays = builder.buildArrays();

    // Assert
    const java::ArrayList<float>& q = arrays.getPositions();
    const java::ArrayList<float>& m = arrays.getNormals();
    ASSERT_EQ(arrays.getVertexCount(), 24);
    for ( int i = 0; i < arrays.getVertexCount(); i += 3 ) {
        Vector3Dd p[3];
        for ( int k = 0; k < 3; k++ ) {
            p[k] = Vector3Dd(q.get(3 * (i + k)), q.get(3 * (i + k) + 1),
                             q.get(3 * (i + k) + 2));
        }
        Vector3Dd cross = p[1].subtract(p[0]).crossProduct(p[2].subtract(p[0]));
        Vector3Dd normal(m.get(3 * i), m.get(3 * i + 1), m.get(3 * i + 2));
        EXPECT_GT(cross.dotProduct(cross), 0);
        EXPECT_GT(cross.dotProduct(normal), 0);
    }
}

TEST(TriangleArrayBuilderTest, given_profilesOfZeroArea_when_built_then_produceNoSurface)
{
    // 1. Arrange
    TriangleArrayBuilder builder(1, true);

    builder.addFrustum(0, 0, 1, 0, 8);
    builder.addDisk(0, 0, 0, true, 8);
    builder.addDisk(0, 0.5, 0.5, false, 8);

    // Action
    TriangleArrayBuilder::TriangleArrays arrays = builder.buildArrays();

    // Assert
    EXPECT_EQ(arrays.getVertexCount(), 0);
}
