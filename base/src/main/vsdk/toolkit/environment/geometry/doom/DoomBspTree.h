#ifndef __DOOM_BSP_TREE__
#define __DOOM_BSP_TREE__

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/doom/DoomBspNode.h"

/**
The nodes of the BSP of a map arranged as a binary tree: the children of a
node (`DoomBspNode::getRightChild` and `getLeftChild`) are indexes, of another
node or, with `DoomBspNode::LEAF_FLAG`, of a leaf (a sub sector). The root is
the only node that no node names as its child; the node builders write it
last, and the engine starts there (`R_RenderBSPNode(numnodes - 1)`).

A child that names a node out of the list, or a node named by two parents,
does not change the parents already found; a list without a single root has
none (NO_NODE).

C++ port of Java's `vsdk.toolkit.environment.geometry.doom.DoomBspTree`.
*/
class DoomBspTree {
  public:
    static constexpr int NO_NODE = -1;

  private:
    java::ArrayList<DoomBspNode> nodes;
    java::ArrayList<int> parents;
    int root;

    void walkSubtree(int index, java::ArrayList<int> &found, java::ArrayList<int> &leaves) const;

  public:
    explicit DoomBspTree(const java::ArrayList<DoomBspNode> &inNodes);

    int getNumberOfNodes() const;
    const DoomBspNode &getNode(int index) const;

    /**
    The index of the root node, or NO_NODE when there is no single root (a map with one leaf has no nodes)
    */
    int getRoot() const;

    /**
    The index of the node that has a node as its child, or NO_NODE for the root
    */
    int getParent(int index) const;

    /**
    The index of the node that is the right child (side 0) or the left child (side 1) of a node, or NO_NODE when that
    child is a leaf or names no node of the list
    */
    int getChildNode(int index, int side) const;

    /**
    The index of the node that has a leaf (a sub sector) as its child, or NO_NODE when no node names it (a map with a
    single leaf has no nodes)
    */
    int getLeafParent(int leaf) const;

    /**
    The number of nodes from the root down to a node: 0 for the root, or -1 for a node that the root does not reach
    */
    int getDepth(int index) const;

    /**
    The nodes of the subtree of a node, the node first and then the nodes of its right child and of its left child, each
    one once
    */
    java::ArrayList<int> getSubtreeNodes(int index) const;

    /**
    The leaves (sub sectors) of the subtree of a node, each one once: those of a node, the right one first, before those
    of its children
    */
    java::ArrayList<int> getSubtreeLeaves(int index) const;
};

#endif
