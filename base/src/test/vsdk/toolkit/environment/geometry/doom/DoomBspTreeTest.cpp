#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/doom/DoomBspTree.h"

/**
A tree of three nodes written as the node builders do, the root last: node 2
has node 0 at its right and node 1 at its left, and the children of nodes 0
and 1 are the leaves 0 to 3.

C++ counterpart of Java's `DoomBspTreeTest`.
*/
namespace {

DoomBspNode node(int rightChild, int leftChild)
{
    return DoomBspNode(Vector2Di(0, 0), Vector2Di(0, 64), Bounds2Di(), Bounds2Di(), rightChild, leftChild);
}

java::ArrayList<DoomBspNode> threeNodes()
{
    java::ArrayList<DoomBspNode> nodes;
    nodes.add(node(0 | DoomBspNode::LEAF_FLAG, 1 | DoomBspNode::LEAF_FLAG));
    nodes.add(node(2 | DoomBspNode::LEAF_FLAG, 3 | DoomBspNode::LEAF_FLAG));
    nodes.add(node(0, 1));
    return nodes;
}

}

TEST(DoomBspTreeTest, RootIsTheNodeWithoutParent)
{
    // Action
    const DoomBspTree tree(threeNodes());

    // Assert
    EXPECT_EQ(tree.getNumberOfNodes(), 3);
    EXPECT_EQ(tree.getRoot(), 2);
    EXPECT_EQ(tree.getParent(2), DoomBspTree::NO_NODE);
    EXPECT_EQ(tree.getParent(0), 2);
    EXPECT_EQ(tree.getParent(1), 2);
}

TEST(DoomBspTreeTest, ChildrenAreNodesOrLeaves)
{
    // Action
    const DoomBspTree tree(threeNodes());

    // Assert
    EXPECT_EQ(tree.getChildNode(2, 0), 0);
    EXPECT_EQ(tree.getChildNode(2, 1), 1);
    EXPECT_EQ(tree.getChildNode(0, 0), DoomBspTree::NO_NODE);
    EXPECT_EQ(tree.getChildNode(1, 1), DoomBspTree::NO_NODE);
    EXPECT_EQ(tree.getDepth(2), 0);
    EXPECT_EQ(tree.getDepth(0), 1);
    EXPECT_EQ(tree.getDepth(1), 1);
}

TEST(DoomBspTreeTest, WithoutASingleRootThereIsNone)
{
    // Arrange
    java::ArrayList<DoomBspNode> twoRoots = threeNodes();
    twoRoots.add(node(4 | DoomBspNode::LEAF_FLAG, 5 | DoomBspNode::LEAF_FLAG));

    // Action
    const DoomBspTree tree(twoRoots);
    const java::ArrayList<DoomBspNode> noNodes;
    const DoomBspTree empty(noNodes);

    // Assert
    EXPECT_EQ(tree.getRoot(), DoomBspTree::NO_NODE);
    EXPECT_EQ(tree.getDepth(0), -1);
    EXPECT_EQ(empty.getRoot(), DoomBspTree::NO_NODE);
    EXPECT_EQ(empty.getNumberOfNodes(), 0);
}

TEST(DoomBspTreeTest, ChildOutOfTheListIsNoNode)
{
    // Arrange
    java::ArrayList<DoomBspNode> nodes;
    nodes.add(node(7, 1 | DoomBspNode::LEAF_FLAG));

    // Action
    const DoomBspTree tree(nodes);

    // Assert
    EXPECT_EQ(tree.getChildNode(0, 0), DoomBspTree::NO_NODE);
    EXPECT_EQ(tree.getRoot(), 0);
}

TEST(DoomBspTreeTest, SubtreeOfANodeHasItsNodesAndItsLeaves)
{
    // Action
    const DoomBspTree tree(threeNodes());

    // Assert: the root and its right subtree first; node 0 holds the leaves 0 and 1
    EXPECT_EQ(tree.getSubtreeNodes(2).size(), 3);
    EXPECT_EQ(tree.getSubtreeNodes(2).get(0), 2);
    EXPECT_EQ(tree.getSubtreeNodes(2).get(1), 0);
    EXPECT_EQ(tree.getSubtreeNodes(2).get(2), 1);
    EXPECT_EQ(tree.getSubtreeLeaves(2).size(), 4);
    EXPECT_EQ(tree.getSubtreeNodes(0).size(), 1);
    EXPECT_EQ(tree.getSubtreeLeaves(0).get(0), 0);
    EXPECT_EQ(tree.getSubtreeLeaves(0).get(1), 1);
    EXPECT_EQ(tree.getSubtreeLeaves(1).get(0), 2);
}

TEST(DoomBspTreeTest, LeafParentIsTheNodeThatNamesTheLeaf)
{
    // Action
    const DoomBspTree tree(threeNodes());

    // Assert
    EXPECT_EQ(tree.getLeafParent(0), 0);
    EXPECT_EQ(tree.getLeafParent(1), 0);
    EXPECT_EQ(tree.getLeafParent(3), 1);
    EXPECT_EQ(tree.getLeafParent(4), DoomBspTree::NO_NODE);
}
