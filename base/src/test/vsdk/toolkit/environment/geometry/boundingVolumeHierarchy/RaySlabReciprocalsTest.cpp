#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/RaySlabReciprocals.h"

TEST(RaySlabReciprocalsTest, DegenerateComponentsUseTheOriginTest) {
    // 1. Arrange
    RaySlabReciprocals r(Vector3Dd(2.0, 5e-13, -4.0));
    RaySlabReciprocals edge(Vector3Dd(1e-12, -1e-12, 0.0));

    // Action
    const double inverseX = r.getInverseX();
    const bool isDegenerateX1 = r.isDegenerateX();
    const bool isDegenerateY1 = r.isDegenerateY();
    const double inverseY = r.getInverseY();
    const double inverseZ = r.getInverseZ();
    const bool isDegenerateZ1 = r.isDegenerateZ();
    const bool isDegenerateX2 = edge.isDegenerateX();
    const bool isDegenerateY2 = edge.isDegenerateY();
    const bool isDegenerateZ2 = edge.isDegenerateZ();

    // Assert
    EXPECT_DOUBLE_EQ(0.5, inverseX);
    EXPECT_FALSE(isDegenerateX1);
    EXPECT_TRUE(isDegenerateY1);
    EXPECT_EQ(0.0, inverseY);
    EXPECT_DOUBLE_EQ(-0.25, inverseZ);
    EXPECT_FALSE(isDegenerateZ1);
    EXPECT_FALSE(isDegenerateX2);
    EXPECT_FALSE(isDegenerateY2);
    EXPECT_TRUE(isDegenerateZ2);
}
