#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "java/util/TreeMap.txx"
#include "vsdk/toolkit/gui/dialog/components/DialogTreeNode.h"

/**
C++ port of `java/base/src/test/vsdk/toolkit/gui/dialog/components/DialogTreeNodeTest.java`.
A node keeps copies of its children, and gives them as a constant list:
`add` returns the copy kept.
*/
TEST(DialogTreeNodeTest, given_tree_when_addingNodes_then_keepsTheirLabelsIdentitiesAndChildren)
{
    // 1. Arrange
    int element = 7;
    DialogTreeNode root("Scene", nullptr);
    DialogTreeNode& group = root.add(DialogTreeNode("Lights", nullptr));

    // Action
    group.add(DialogTreeNode("Light 1", &element));

    // Assert
    ASSERT_EQ(root.getChildren().size(), 1);
    const DialogTreeNode& light = root.getChildren().get(0).getChildren().get(0);
    EXPECT_STREQ(light.getLabel().c_str(), "Light 1");
    EXPECT_EQ(light.getIdentity(), &element);
    EXPECT_EQ(root.getIdentity(), nullptr);
    EXPECT_STREQ(group.toString().c_str(), "Lights");
}
