#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "java/util/TreeMap.txx"
#include "vsdk/toolkit/gui/dialog/components/DialogTreeNode.h"

TEST(DialogTreeNodeTest, KeepsLabelsIdentitiesAndChildren)
{
    // 1. Arrange
    int element = 7;
    DialogTreeNode root("Scene", nullptr);
    DialogTreeNode& group = root.add(DialogTreeNode("Lights", nullptr));

    // Action
    group.add(DialogTreeNode("Light 1", &element));

    // Assert
    ASSERT_EQ(root.getChildren().size(), 1u);
    const DialogTreeNode& light = root.getChildren().get(0).getChildren().get(0);
    EXPECT_STREQ(light.getLabel().c_str(), "Light 1");
    EXPECT_EQ(light.getIdentity(), &element);
    EXPECT_EQ(root.getIdentity(), nullptr);
    EXPECT_STREQ(group.toString().c_str(), "Lights");
}
