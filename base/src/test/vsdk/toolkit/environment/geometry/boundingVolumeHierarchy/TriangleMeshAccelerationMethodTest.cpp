#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/TriangleAccelerationStructure.h"

TEST(TriangleMeshAccelerationMethodTest, NamesRoundTrip) {
    // 1. Arrange
    TriangleMeshAccelerationMethod unused = TriangleMeshAccelerationMethod::BRUTE_FORCE;
    TriangleMeshAccelerationMethod voxel = TriangleMeshAccelerationMethod::BRUTE_FORCE;

    // Action
    const bool method1 = TriangleMeshAccelerationMethodUtil::fromName("octree", unused);
    TriangleAccelerationStructure* create = TriangleAccelerationStructure::create(
        TriangleMeshAccelerationMethod::BRUTE_FORCE);
    const bool method2 = TriangleMeshAccelerationMethodUtil::fromName("voxel", voxel);
    TriangleAccelerationStructure *grid = TriangleAccelerationStructure::create(voxel);

    // Action / Assert
    for (int code = 0; code < TriangleMeshAccelerationMethodUtil::COUNT; code++) {
        const TriangleMeshAccelerationMethod method =
            TriangleMeshAccelerationMethodUtil::fromCode(code);
        TriangleMeshAccelerationMethod parsed = TriangleMeshAccelerationMethod::BRUTE_FORCE;
        EXPECT_TRUE(TriangleMeshAccelerationMethodUtil::fromName(
            TriangleMeshAccelerationMethodUtil::name(method), parsed));
        EXPECT_TRUE(parsed == method);
    }

    // Assert
    EXPECT_FALSE(method1);
    EXPECT_TRUE(create == 0);
    EXPECT_TRUE(method2);
    ASSERT_TRUE(grid != 0);
    EXPECT_TRUE(grid->getMethod() == TriangleMeshAccelerationMethod::VOXEL_GRID);
    delete grid;
}
