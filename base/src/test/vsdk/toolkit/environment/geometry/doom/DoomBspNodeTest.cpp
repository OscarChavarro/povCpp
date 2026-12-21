#include <gtest/gtest.h>

#include "vsdk/toolkit/environment/geometry/doom/DoomBspNode.h"

TEST(DoomBspNodeTest, ChildrenAndBoundsBySide)
{
    // Arrange
    const Bounds2Di right(Vector2Di(0, 0), Vector2Di(10, 20));
    const Bounds2Di left(Vector2Di(-10, 0), Vector2Di(0, 20));
    const DoomBspNode node(Vector2Di(0, 0), Vector2Di(0, 20), right, left, 3, 7 | DoomBspNode::LEAF_FLAG);

    // Assert
    EXPECT_EQ(node.getChild(0), 3);
    EXPECT_EQ(node.getChild(1), 0x8007);
    EXPECT_EQ(node.getBounds(0), right);
    EXPECT_EQ(node.getBounds(1), left);
    EXPECT_EQ(node.getPartitionDirection(), Vector2Di(0, 20));
}

TEST(DoomBspNodeTest, SubSectorFlag)
{
    // Assert
    EXPECT_FALSE(DoomBspNode::isLeaf(3));
    EXPECT_EQ(DoomBspNode::indexOf(3), 3);
    EXPECT_TRUE(DoomBspNode::isLeaf(0x8007));
    EXPECT_EQ(DoomBspNode::indexOf(0x8007), 7);
    EXPECT_TRUE(DoomBspNode::isLeaf(0xffff));
    EXPECT_EQ(DoomBspNode::indexOf(0xffff), 0x7fff);
}
