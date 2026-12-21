#ifndef __DOOM_BSP_LEAF_BOUNDARY__
#define __DOOM_BSP_LEAF_BOUNDARY__

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector2Di.h"

class DoomBspTree;
class DoomMap;

/**
The boundary of a leaf of the BSP of a map (DoomBspLeaf, a sub sector): the
edges of its convex polygon (DoomBspLeafPolygons), counterclockwise seen from
above, each one a wall or an opening.

A wall is an edge on the line of one of the line segments of the leaf. An
opening is an edge where the leaf touches another leaf without a wall, which
the SSECTORS and SEGS lumps do not store: it comes from a cut of the BSP, and
lies on the partition line of a node above the leaf. Each opening names the
nearest of those nodes, or none (DoomBspTree::NO_NODE) for an edge of the box
of the vertices of the map that no node cut. An edge on the line of a line
segment is a wall also when it lies on a partition line, as the node builders
take the lines of the segs as partition lines.

C++ port of Java's `vsdk.toolkit.environment.geometry.doom.DoomBspLeafBoundary`.
C++ port note: the arrays of the edges are lists.
*/
class DoomBspLeafBoundary {
public:
    /// What getEdgeLineSegment gives for an opening
    static constexpr int NO_LINE_SEGMENT = -1;
    /// Distance, in map units, under which a corner is on a line: the corners of the polygons are rounded
    static constexpr double ON_LINE = 0.01;

private:
    int leaf;
    java::ArrayList<Vector2Dd> corners;
    java::ArrayList<int> lineSegments;
    java::ArrayList<int> partitionNodes;

    int findLineSegment(const DoomMap& map, const Vector2Dd& start,
                        const Vector2Dd& end) const;

    int findPartitionNode(const DoomBspTree& tree, const Vector2Dd& start,
                          const Vector2Dd& end) const;

    static bool isOnLine(const Vector2Dd& point, const Vector2Di& origin,
                         const Vector2Di& direction);

public:
    /**
    @param map the map of the leaf
    @param tree the nodes of the map as a tree
    @param polygon the polygon of the leaf (DoomBspLeafPolygons::getPolygon),
    empty for a leaf without area
    @param inLeaf the index of the leaf in DoomMap::getLeaves()
    */
    DoomBspLeafBoundary(const DoomMap& map, const DoomBspTree& tree,
                        const java::ArrayList<Vector2Dd>& polygon, int inLeaf);

    int getLeaf() const;

    int getEdgeCount() const;

    const Vector2Dd& getEdgeStart(int edge) const;

    const Vector2Dd& getEdgeEnd(int edge) const;

    bool isWall(int edge) const;

    /**
    The line segment on whose line a wall lies, an index in
    DoomMap::getLineSegments(), or NO_LINE_SEGMENT for an opening
    */
    int getEdgeLineSegment(int edge) const;

    /**
    The nearest node above the leaf on whose partition line an opening lies,
    or DoomBspTree::NO_NODE for a wall or an edge of the box of the map
    */
    int getEdgePartitionNode(int edge) const;

    /**
    The mean of the corners of the polygon, which is inside it, or the origin
    for a leaf without area
    */
    Vector2Dd getCenter() const;
};

#endif
