#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/AabbBoundingVolume.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"

TEST(AabbBoundingVolumeTest, FiltersAreConservativeAndCopiesAreIndependent) {
    // 1. Arrange
    AabbBoundingVolume volume(Vector3Dd(-1, -1, -1), Vector3Dd(1, 1, 1));
    const PreRayHitElement &filter = volume;
    Ray hit(Vector3Dd(-5, 0, 0), Vector3Dd(1, 0, 0));
    Ray miss(Vector3Dd(-5, 3, 0), Vector3Dd(1, 0, 0));

    // Action
    const bool mayHit1 = filter.mayIntersect(hit);
    const bool mayHit2 = filter.mayIntersect(miss);
    const bool mayHitBefore1 = filter.mayIntersectBefore(hit, 4.0);
    const bool mayHitBefore2 = filter.mayIntersectBefore(hit, 3.0);
    const bool containsPoint = volume.containsPoint(Vector3Dd(0, 0, 0), 0.0);
    BoundingVolumeHierarchy *copy = volume.copy();
    const AxisAlignedBoundingBox axisAlignedExtent = copy->axisAlignedExtent();

    // Assert
    EXPECT_TRUE(mayHit1);
    EXPECT_FALSE(mayHit2);
    EXPECT_TRUE(mayHitBefore1);
    EXPECT_FALSE(mayHitBefore2);
    EXPECT_TRUE(containsPoint);
    EXPECT_EQ(Vector3Dd(1, 1, 1), axisAlignedExtent.getMax());
    EXPECT_FALSE(copy->isUnbounded());
    delete copy;
    EXPECT_TRUE(AabbBoundingVolume().isUnbounded());
}
