#include "vsdk/toolkit/environment/geometry/doom/DoomBspTree.h"

#include "java/util/ArrayList.txx"

constexpr int DoomBspTree::NO_NODE;

DoomBspTree::DoomBspTree(const java::ArrayList<DoomBspNode> &inNodes)
    : nodes(inNodes), parents(), root(NO_NODE)
{
    const int count = static_cast<int>(nodes.size());
    for ( int i = 0; i < count; i++ ) {
        parents.add(NO_NODE);
    }
    for ( int i = 0; i < count; i++ ) {
        for ( int side = 0; side < 2; side++ ) {
            const int child = getChildNode(i, side);
            if ( child != NO_NODE && child != i && parents.get(child) == NO_NODE ) {
                parents.set(child, i);
            }
        }
    }
    int found = NO_NODE;
    int orphans = 0;
    for ( int i = 0; i < count; i++ ) {
        if ( parents.get(i) == NO_NODE ) {
            found = i;
            orphans++;
        }
    }
    root = orphans == 1 ? found : NO_NODE;
}

int DoomBspTree::getNumberOfNodes() const
{
    return static_cast<int>(nodes.size());
}

const DoomBspNode &DoomBspTree::getNode(int index) const
{
    return nodes.get(index);
}

int DoomBspTree::getRoot() const
{
    return root;
}

int DoomBspTree::getParent(int index) const
{
    return parents.get(index);
}

int DoomBspTree::getChildNode(int index, int side) const
{
    const int child = nodes.get(index).getChild(side);
    if ( DoomBspNode::isLeaf(child) || child >= getNumberOfNodes() ) {
        return NO_NODE;
    }
    return child;
}

int DoomBspTree::getLeafParent(int leaf) const
{
    for ( int i = 0; i < nodes.size(); i++ ) {
        for ( int side = 0; side < 2; side++ ) {
            const int child = nodes.get(i).getChild(side);
            if ( DoomBspNode::isLeaf(child) && DoomBspNode::indexOf(child) == leaf ) {
                return i;
            }
        }
    }
    return NO_NODE;
}

int DoomBspTree::getDepth(int index) const
{
    const int count = getNumberOfNodes();
    int depth = 0;
    int node = index;
    while ( parents.get(node) != NO_NODE && depth <= count ) {
        node = parents.get(node);
        depth++;
    }
    return node == root && depth <= count ? depth : -1;
}

java::ArrayList<int> DoomBspTree::getSubtreeNodes(int index) const
{
    java::ArrayList<int> found;
    java::ArrayList<int> leaves;
    walkSubtree(index, found, leaves);
    return found;
}

java::ArrayList<int> DoomBspTree::getSubtreeLeaves(int index) const
{
    java::ArrayList<int> found;
    java::ArrayList<int> leaves;
    walkSubtree(index, found, leaves);
    return leaves;
}

void DoomBspTree::walkSubtree(int index, java::ArrayList<int> &found, java::ArrayList<int> &leaves) const
{
    const int count = getNumberOfNodes();
    java::ArrayList<bool> visited;
    for ( int i = 0; i < count; i++ ) {
        visited.add(false);
    }
    java::ArrayList<int> pending;
    pending.add(index);
    while ( !pending.isEmpty() ) {
        const int node = pending.get(pending.size() - 1);
        pending.remove(pending.size() - 1);
        if ( node < 0 || node >= count || visited.get(node) ) {
            continue;
        }
        visited.set(node, true);
        found.add(node);
        for ( int side = 0; side < 2; side++ ) {
            const int child = nodes.get(node).getChild(side);
            if ( DoomBspNode::isLeaf(child) ) {
                leaves.add(DoomBspNode::indexOf(child));
            }
        }
        // The left child is pushed first, so that the right one is walked first
        for ( int side = 1; side >= 0; side-- ) {
            const int child = nodes.get(node).getChild(side);
            if ( !DoomBspNode::isLeaf(child) ) {
                pending.add(child);
            }
        }
    }
}
