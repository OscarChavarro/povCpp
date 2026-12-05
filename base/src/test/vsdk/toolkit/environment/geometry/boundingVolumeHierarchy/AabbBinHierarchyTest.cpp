#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/AabbBinHierarchy.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/AxisAlignedBoundingBox.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/RaySlabReciprocals.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"

static void addUnitBox(java::ArrayList<AxisAlignedBoundingBox> &boxes,
    java::ArrayList<int> &ids, double x, int id)
{
    boxes.add(AxisAlignedBoundingBox(Vector3Dd(x, -0.5, -0.5), Vector3Dd(x + 1, 0.5, 0.5)));
    ids.add(id);
}

TEST(AabbBinHierarchyTest, BinsFollowCentroidOrderAlongTheWidestAxis) {
    // 1. Arrange
    java::ArrayList<AxisAlignedBoundingBox> boxes;
    java::ArrayList<int> ids;
    // Twenty boxes on the x axis given in reverse order, ids 100..119.
    for (int i = 0; i < 20; i++) addUnitBox(boxes, ids, 3.0 * (19 - i), 100 + i);
    AabbBinHierarchy hierarchy;

    // Action
    hierarchy.build(boxes, ids);

    // Assert
    EXPECT_EQ(4, hierarchy.getBinCount());
    EXPECT_EQ(20, hierarchy.getMemberCount());
    EXPECT_DOUBLE_EQ(0.0, hierarchy.getBinBounds(0).getMin().x());
    EXPECT_DOUBLE_EQ(13.0, hierarchy.getBinBounds(0).getMax().x());
    EXPECT_DOUBLE_EQ(57.0 + 1.0, hierarchy.getBinBounds(3).getMax().x());
}

TEST(AabbBinHierarchyTest, QueriesListEveryCrossedPrimitiveAndNoOther) {
    // 1. Arrange
    java::ArrayList<AxisAlignedBoundingBox> boxes;
    java::ArrayList<int> ids;
    for (int i = 0; i < 20; i++) addUnitBox(boxes, ids, 3.0 * i, i);
    AabbBinHierarchy hierarchy;
    hierarchy.build(boxes, ids);
    int out[32];
    // A vertical ray through the box at x in [9, 10] crosses only id 3.
    Ray vertical(Vector3Dd(9.5, 5, 0), Vector3Dd(0, -1, 0));
    // A ray along the row crosses all of them, in bin and member order.
    Ray along(Vector3Dd(-5, 0, 0), Vector3Dd(1, 0, 0));
    Ray away(Vector3Dd(-5, 0, 0), Vector3Dd(-1, 0, 0));
    AabbBinHierarchy empty;
    empty.build(java::ArrayList<AxisAlignedBoundingBox>(), java::ArrayList<int>());

    // Action
    const int gathered1 = hierarchy.gatherCandidates(vertical,
        RaySlabReciprocals(vertical.getDirection()), out, 32);

    // Assert
    ASSERT_EQ(1, gathered1);
    EXPECT_EQ(3, out[0]);

    // Action
    const int gathered2 = hierarchy.gatherCandidates(along,
        RaySlabReciprocals(along.getDirection()), out, 32);

    // Assert
    ASSERT_EQ(20, gathered2);
    for (int i = 0; i < 20; i++) EXPECT_EQ(i, out[i]);

    // Action
    const int gathered3 = hierarchy.gatherCandidates(along,
        RaySlabReciprocals(along.getDirection()), out, 5);
    const int gathered4 = hierarchy.gatherCandidates(away,
        RaySlabReciprocals(away.getDirection()), out, 32);
    const int gathered5 =
        empty.gatherCandidates(along, RaySlabReciprocals(along.getDirection()), out, 32);

    // Assert
    EXPECT_EQ(-1, gathered3);
    EXPECT_EQ(0, gathered4);
    EXPECT_EQ(0, empty.getBinCount());
    EXPECT_EQ(0, gathered5);
}
