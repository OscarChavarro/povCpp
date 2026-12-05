#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/scene/csg/CsgSegmentClassification.txx"
#include "vsdk/toolkit/environment/scene/csg/CsgTree.h"

TEST(CsgTreeTest, OperationEditsAreStructureEdits) {
    // 1. Arrange
    CsgTree tree(CsgOperation::UNION);
    long long before = 0, after = 0;

    // Action
    const bool versionKnown1 = tree.queryStructureVersion(before);

    // Assert
    ASSERT_TRUE(versionKnown1);

    // Action
    tree.setOperation(CsgOperation::INTERSECTION);
    const bool versionKnown2 = tree.queryStructureVersion(after);

    // Assert
    ASSERT_TRUE(versionKnown2);
    EXPECT_EQ(CsgOperation::INTERSECTION, tree.getOperation());
    EXPECT_NE(before, after);
}
