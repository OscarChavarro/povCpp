#ifndef __DOOM_BSP_NODE__
#define __DOOM_BSP_NODE__

#include "vsdk/toolkit/common/linealAlgebra/Bounds2Di.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector2Di.h"

/**
A record of the NODES lump: an inner node of the BSP of a map. Its
partition line goes through `partitionOrigin` in the direction of
`partitionDirection`; the right child holds the space at its right (the
front), the left child the space at its left (the back). Each child comes
with the bounds of its space. A child is another node, or a leaf when
it has LEAF_FLAG.

The 2D BSP of a map (DoomBspTree) is the one whose root is the last node
of the sequence of nodes of the .wad, the last record of the NODES lump:
the node builders write the children of a node before the node itself.
*/
class DoomBspNode
{
  private:
    Vector2Di partitionOrigin;
    Vector2Di partitionDirection;
    Bounds2Di rightBounds;
    Bounds2Di leftBounds;
    int rightChild;
    int leftChild;

  public:
    static constexpr int LEAF_FLAG = 0x8000;

    // Only used by ArrayList
    DoomBspNode();

    DoomBspNode(const Vector2Di &inPartitionOrigin, const Vector2Di &inPartitionDirection,
                const Bounds2Di &inRightBounds, const Bounds2Di &inLeftBounds, int inRightChild, int inLeftChild);

    const Vector2Di &getPartitionOrigin() const;
    const Vector2Di &getPartitionDirection() const;
    const Bounds2Di &getRightBounds() const;
    const Bounds2Di &getLeftBounds() const;
    int getRightChild() const;
    int getLeftChild() const;
    int getChild(int side) const;
    const Bounds2Di &getBounds(int side) const;

    static bool isLeaf(int child);
    static int indexOf(int child);
};

inline DoomBspNode::DoomBspNode()
    : partitionOrigin(), partitionDirection(), rightBounds(), leftBounds(), rightChild(), leftChild()
{
}

inline DoomBspNode::DoomBspNode(const Vector2Di &inPartitionOrigin, const Vector2Di &inPartitionDirection,
                                const Bounds2Di &inRightBounds, const Bounds2Di &inLeftBounds, int inRightChild,
                                int inLeftChild)
    : partitionOrigin(inPartitionOrigin), partitionDirection(inPartitionDirection), rightBounds(inRightBounds),
      leftBounds(inLeftBounds), rightChild(inRightChild), leftChild(inLeftChild)
{
}

inline const Vector2Di &DoomBspNode::getPartitionOrigin() const
{
    return partitionOrigin;
}

inline const Vector2Di &DoomBspNode::getPartitionDirection() const
{
    return partitionDirection;
}

inline const Bounds2Di &DoomBspNode::getRightBounds() const
{
    return rightBounds;
}

inline const Bounds2Di &DoomBspNode::getLeftBounds() const
{
    return leftBounds;
}

/**
The child as written in the lump, with LEAF_FLAG when it is a leaf
*/
inline int DoomBspNode::getRightChild() const
{
    return rightChild;
}

inline int DoomBspNode::getLeftChild() const
{
    return leftChild;
}

/**
The right child (side 0) or the left child (side 1)
*/
inline int DoomBspNode::getChild(int side) const
{
    return side == 0 ? rightChild : leftChild;
}

inline const Bounds2Di &DoomBspNode::getBounds(int side) const
{
    return side == 0 ? rightBounds : leftBounds;
}

inline bool DoomBspNode::isLeaf(int child)
{
    return (child & LEAF_FLAG) != 0;
}

/**
The index of the node or of the leaf that a child names
*/
inline int DoomBspNode::indexOf(int child)
{
    return child & ~LEAF_FLAG;
}

#endif
