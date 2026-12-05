#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/AxisAlignedBoundingBox.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/RaySlabReciprocals.h"
#include "vsdk/toolkit/environment/geometry/element/GeometryBounds.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"

TEST(AxisAlignedBoundingBoxTest, ForwardSlabTestAgreesWithCachedReciprocals) {
    // 1. Arrange
    AxisAlignedBoundingBox box(Vector3Dd(-1, -1, -1), Vector3Dd(1, 1, 1));
    const Vector3Dd origins[] = {
        Vector3Dd(-3, 0, 0), Vector3Dd(3, 0, 0), Vector3Dd(0, 0, 0),
        Vector3Dd(-3, 2, 0), Vector3Dd(-3, 1, 0), Vector3Dd(0, 0, 5)};
    const Vector3Dd directions[] = {
        Vector3Dd(1, 0, 0), Vector3Dd(1, 0, 0), Vector3Dd(0, 1, 0),
        Vector3Dd(1, 0, 0), Vector3Dd(1, 0, 0), Vector3Dd(0.1, 0.1, -1)};
    const bool expected[] = {true, false, true, false, true, true};

    // Action / Assert
    for (int i = 0; i < 6; i++) {
        Ray ray(origins[i], directions[i]);
        EXPECT_EQ(expected[i], box.intersectsRayForward(ray)) << i;
        EXPECT_EQ(expected[i],
            box.intersectsRayForward(ray, RaySlabReciprocals(directions[i]))) << i;
    }
}

TEST(AxisAlignedBoundingBoxTest, BoundedSlabTestStopsAtMaximumParameter) {
    // 1. Arrange
    AxisAlignedBoundingBox box(Vector3Dd(2, -1, -1), Vector3Dd(4, 1, 1));
    Ray ray(Vector3Dd(0, 0, 0), Vector3Dd(1, 0, 0));
    Ray backwards(Vector3Dd(0, 0, 0), Vector3Dd(-1, 0, 0));

    // Action
    const bool intersectsRayBefore1 = box.intersectsRayBefore(ray, 10.0);
    const bool intersectsRayBefore2 = box.intersectsRayBefore(ray, 2.0);
    const bool intersectsRayBefore3 = box.intersectsRayBefore(ray, 1.5);
    const bool intersectsRayBefore4 = box.intersectsRayBefore(backwards, 10.0);
    const bool intersectsRayForward = box.intersectsRayForward(backwards);

    // Assert
    EXPECT_TRUE(intersectsRayBefore1);
    EXPECT_TRUE(intersectsRayBefore2);
    EXPECT_FALSE(intersectsRayBefore3);
    EXPECT_FALSE(intersectsRayBefore4);
    EXPECT_FALSE(intersectsRayForward);
}

TEST(AxisAlignedBoundingBoxTest, CombinationsAndUnboundedState) {
    // 1. Arrange
    AxisAlignedBoundingBox a(Vector3Dd(0, 0, 0), Vector3Dd(2, 2, 2));
    AxisAlignedBoundingBox b(Vector3Dd(1, -1, 1), Vector3Dd(3, 1, 4));

    // Action
    AxisAlignedBoundingBox u = a.enclosing(b);
    const AxisAlignedBoundingBox expandedBy =
        AxisAlignedBoundingBox::empty().expandedBy(Vector3Dd(5, 6, 7));
    const double extent1 = b.extent(0);
    const double extent2 = b.extent(2);
    const AxisAlignedBoundingBox unbounded = AxisAlignedBoundingBox::unbounded();

    // Assert
    EXPECT_EQ(Vector3Dd(0, -1, 0), u.getMin());
    EXPECT_EQ(Vector3Dd(3, 2, 4), u.getMax());

    // Action
    AxisAlignedBoundingBox n = a.intersection(b);
    const Vector3Dd centroid = a.centroid();
    const bool containsPointWithTolerance1 =
        a.containsPointWithTolerance(Vector3Dd(2.05, 1, 1), 0.1);
    const bool containsPointWithTolerance2 =
        a.containsPointWithTolerance(Vector3Dd(2.2, 1, 1), 0.1);

    // Assert
    EXPECT_EQ(Vector3Dd(1, 0, 1), n.getMin());
    EXPECT_EQ(Vector3Dd(2, 1, 2), n.getMax());
    EXPECT_EQ(Vector3Dd(1, 1, 1), centroid);
    EXPECT_DOUBLE_EQ(5.0, expandedBy.getMin().x());
    EXPECT_DOUBLE_EQ(2.0, extent1);
    EXPECT_DOUBLE_EQ(3.0, extent2);
    EXPECT_TRUE(unbounded.isUnbounded());
    EXPECT_FALSE(a.isUnbounded());
    EXPECT_TRUE(containsPointWithTolerance1);
    EXPECT_FALSE(containsPointWithTolerance2);
}

TEST(AxisAlignedBoundingBoxTest, MeasuresMarginsCornersAndPlaneSides) {
    // 1. Arrange
    AxisAlignedBoundingBox b(Vector3Dd(1, -1, 1), Vector3Dd(3, 1, 4));
    Vector3Dd c[8];
    AxisAlignedBoundingBox touching(Vector3Dd(3, 1, 4), Vector3Dd(5, 5, 5));
    AxisAlignedBoundingBox apart(Vector3Dd(3.5, 0, 0), Vector3Dd(5, 5, 5));

    // Action
    const double maxExtent1 = b.maxExtent();
    const double maxExtent2 =
        AxisAlignedBoundingBox(Vector3Dd(0, 0, 0), Vector3Dd(2, 2, 1)).maxExtent();
    // Extents (2, 2, 3) at half: margins 1.25 (the minimum), 1.25 and 1.5
    AxisAlignedBoundingBox grown = b.expandedByRelativeMargin(0.5, 1.25);
    b.corners(c);

    // Assert
    EXPECT_DOUBLE_EQ(3.0, maxExtent1);
    EXPECT_DOUBLE_EQ(2.0, maxExtent2);
    EXPECT_EQ(Vector3Dd(-0.25, -2.25, -0.5), grown.getMin());
    EXPECT_EQ(Vector3Dd(4.25, 2.25, 5.5), grown.getMax());
    EXPECT_EQ(Vector3Dd(1, -1, 1), c[0]);
    EXPECT_EQ(Vector3Dd(3, -1, 1), c[1]);
    EXPECT_EQ(Vector3Dd(1, 1, 1), c[2]);
    EXPECT_EQ(Vector3Dd(3, 1, 4), c[7]);
    EXPECT_FALSE(b.isDisjointFrom(touching));
    EXPECT_TRUE(b.isDisjointFrom(apart));
    EXPECT_TRUE(apart.isDisjointFrom(b));

    // Plane x = 3: the box lies on its back side, touching it
    EXPECT_TRUE(b.isBehindPlane(Vector3Dd(1, 0, 0), -3.0));
    EXPECT_FALSE(b.isBehindPlane(Vector3Dd(1, 0, 0), -2.5));
    EXPECT_TRUE(b.isBehindPlane(Vector3Dd(-1, 0, 0), 0.5));
}

TEST(AxisAlignedBoundingBoxTest, ClipRaySegmentReturnsTheClippedInterval) {
    // 1. Arrange
    AxisAlignedBoundingBox box(Vector3Dd(2, -1, -1), Vector3Dd(4, 1, 1));
    Ray ray(Vector3Dd(0, 0, 0), Vector3Dd(1, 0, 0));

    double tMin = 0.0;
    double tMax = 10.0;
    // A zero direction component tests the origin against that slab
    Ray above(Vector3Dd(0, 2, 0), Vector3Dd(1, 0, 0));

    // Action
    const bool clipped1 = box.clipRaySegment(ray, &tMin, &tMax, 0.0);

    // Assert
    EXPECT_TRUE(clipped1);
    EXPECT_DOUBLE_EQ(2.0, tMin);
    EXPECT_DOUBLE_EQ(4.0, tMax);

    // Action
    tMin = 0.0;
    tMax = 1.5;
    const bool clipped2 = box.clipRaySegment(ray, &tMin, &tMax, 0.0);
    // Inside the box the whole interval survives: not reported as a crossing
    tMin = 2.5;
    tMax = 3.0;
    const bool clipped3 = box.clipRaySegment(ray, &tMin, &tMax, 0.0);
    tMin = 0.0;
    tMax = 10.0;
    const bool clipped4 = box.clipRaySegment(above, &tMin, &tMax, 0.0);
    const bool clipped5 = box.clipRaySegment(ray, nullptr, &tMax, 0.0);

    // Assert
    EXPECT_FALSE(clipped2);
    EXPECT_FALSE(clipped3);
    EXPECT_FALSE(clipped4);
    EXPECT_FALSE(clipped5);
}

TEST(AxisAlignedBoundingBoxTest, TransformedCornersEncloseThePlacedBox) {
    // 1. Arrange
    Matrix4x4d translation;
    translation = translation.translation(10, 0, 0);
    AxisAlignedBoundingBox placed = AxisAlignedBoundingBox::fromTransformedCorners(
        Vector3Dd(-1, -1, -1), Vector3Dd(1, 1, 1), &translation);
    AxisAlignedBoundingBox same = AxisAlignedBoundingBox::fromTransformedCorners(
        Vector3Dd(-1, -1, -1), Vector3Dd(1, 1, 1), nullptr);

    // Action
    const bool containsPointWithTolerance =
        placed.containsPointWithTolerance(placed.centroid(), 0.0);
    const double extent = placed.extent(0);

    // Assert
    EXPECT_EQ(Vector3Dd(-1, -1, -1), same.getMin());
    EXPECT_FALSE(placed.isUnbounded());
    EXPECT_TRUE(containsPointWithTolerance);
    EXPECT_DOUBLE_EQ(2.0, extent);
    EXPECT_DOUBLE_EQ(9.0, placed.getMin().x());
    EXPECT_DOUBLE_EQ(11.0, placed.getMax().x());
}

TEST(AxisAlignedBoundingBoxTest, FromGeometryBoundsKeepsOnlyFiniteBounds) {
    // 1. Arrange
    GeometryBounds finite;
    GeometryBounds other;
    other.setUnbounded();

    // Action
    const bool finiteSet = finite.setFinite(Vector3Dd(-1, -2, -3), Vector3Dd(4, 5, 6));
    AxisAlignedBoundingBox box = AxisAlignedBoundingBox::fromGeometryBounds(finite);
    const AxisAlignedBoundingBox converted1 = AxisAlignedBoundingBox::fromGeometryBounds(other);
    other.setEmpty();
    const AxisAlignedBoundingBox converted2 = AxisAlignedBoundingBox::fromGeometryBounds(other);
    other.setIndeterminate();
    const AxisAlignedBoundingBox converted3 = AxisAlignedBoundingBox::fromGeometryBounds(other);

    // Assert
    ASSERT_TRUE(finiteSet);
    EXPECT_EQ(Vector3Dd(-1, -2, -3), box.getMin());
    EXPECT_EQ(Vector3Dd(4, 5, 6), box.getMax());
    EXPECT_TRUE(converted1.isUnbounded());
    EXPECT_TRUE(converted2.isUnbounded());
    EXPECT_TRUE(converted3.isUnbounded());
}
