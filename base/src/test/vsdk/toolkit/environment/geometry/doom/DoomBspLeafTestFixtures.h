#ifndef __DOOM_BSP_LEAF_TEST_FIXTURES__
#define __DOOM_BSP_LEAF_TEST_FIXTURES__

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/doom/DoomLineSideIndex.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMap.h"

/**
Maps for the tests of the leaves of the BSP.

C++ counterpart of Java's `DoomBspLeafTestFixtures`.
*/
class DoomBspLeafTestFixtures {
private:
    DoomBspLeafTestFixtures();

public:
    /**
    A square room from (0, 0) to (128, 128), one sector with four walls, split
    by the only node along x = 64 without a wall there: the leaf 0, at the right
    of the partition (x > 64), has the segs 0 to 2 (the top, right and bottom
    walls of its half), the leaf 1 the segs 3 to 5, and the half of each leaf
    on x = 64 is an opening.
    */
    static DoomMap splitRoom();

    /**
    The room of splitRoom with four lines, one per wall, so that the node cuts
    the top line (0, from (0, 128) to (128, 128)) and the bottom line (2, from
    (128, 0) to (0, 0)) in two line segments each: the leaf 0 (x > 64) has the
    segs 0 (the right half of the line 0, offset 64), 1 (the line 1) and 2 (the
    first half of the line 2), and the leaf 1 the segs 3 (the second half of
    the line 2, offset 64), 4 (the line 3) and 5 (the left half of the line 0).
    */
    static DoomMap splitLines();
};

inline DoomMap DoomBspLeafTestFixtures::splitRoom()
{
    java::ArrayList<Vector2Di> vertices;
    vertices.add(Vector2Di(0, 0));
    vertices.add(Vector2Di(64, 0));
    vertices.add(Vector2Di(128, 0));
    vertices.add(Vector2Di(128, 128));
    vertices.add(Vector2Di(64, 128));
    vertices.add(Vector2Di(0, 128));
    java::ArrayList<DoomSector> sectors;
    sectors.add(DoomSector(0, 128, java::String("FLOOR4_8"), java::String("CEIL3_5"), 160, 0, 0));
    java::ArrayList<DoomLineSide> sides;
    sides.add(DoomLineSide(Vector2Di(0, 0), java::String("-"), java::String("-"), java::String("-"), 0));
    const int walls[6][2] = { {4, 3}, {3, 2}, {2, 1}, {1, 0}, {0, 5}, {5, 4} };
    const int angles[6] = { 0, -0x4000, -0x8000, -0x8000, 0x4000, 0 };
    java::ArrayList<DoomLine> lines;
    java::ArrayList<DoomBspLineSegment> segs;
    for ( int i = 0; i < 6; i++ ) {
        lines.add(DoomLine(walls[i][0], walls[i][1], 1, 0, 0, 0,
                           DoomLineSideIndexUtil::getIndex(DoomLineSideIndex::NO_SIDE)));
        segs.add(DoomBspLineSegment(walls[i][0], walls[i][1], angles[i], i, 0, 0));
    }
    java::ArrayList<DoomBspLeaf> subSectors;
    subSectors.add(DoomBspLeaf(3, 0));
    subSectors.add(DoomBspLeaf(3, 3));
    java::ArrayList<DoomBspNode> nodes;
    nodes.add(DoomBspNode(Vector2Di(64, 0), Vector2Di(0, 128), Bounds2Di(Vector2Di(64, 0), Vector2Di(128, 128)),
                          Bounds2Di(Vector2Di(0, 0), Vector2Di(64, 128)), 0 | DoomBspNode::LEAF_FLAG,
                          1 | DoomBspNode::LEAF_FLAG));
    java::ArrayList<short> blockWords;
    java::ArrayList<unsigned char> rejectBytes;
    return DoomMap(java::String("TEST"), DoomSkyBackground(java::String("F_SKY1"), java::String("SKY1")), vertices,
                   sectors, sides, lines, segs, subSectors, nodes, DoomLineBlockGrid(blockWords),
                   DoomSectorReachRejectionTable(1, rejectBytes));
}

inline DoomMap DoomBspLeafTestFixtures::splitLines()
{
    const DoomMap room = splitRoom();
    const int none = DoomLineSideIndexUtil::getIndex(DoomLineSideIndex::NO_SIDE);
    java::ArrayList<DoomLine> lines;
    lines.add(DoomLine(5, 3, 1, 0, 0, 0, none));
    lines.add(DoomLine(3, 2, 1, 0, 0, 0, none));
    lines.add(DoomLine(2, 0, 1, 0, 0, 0, none));
    lines.add(DoomLine(0, 5, 1, 0, 0, 0, none));
    java::ArrayList<DoomBspLineSegment> segs;
    segs.add(DoomBspLineSegment(4, 3, 0, 0, 0, 64));
    segs.add(DoomBspLineSegment(3, 2, -0x4000, 1, 0, 0));
    segs.add(DoomBspLineSegment(2, 1, -0x8000, 2, 0, 0));
    segs.add(DoomBspLineSegment(1, 0, -0x8000, 2, 0, 64));
    segs.add(DoomBspLineSegment(0, 5, 0x4000, 3, 0, 0));
    segs.add(DoomBspLineSegment(5, 4, 0, 0, 0, 0));
    java::ArrayList<short> blockWords;
    java::ArrayList<unsigned char> rejectBytes;
    return DoomMap(java::String("TEST"), DoomSkyBackground(java::String("F_SKY1"), java::String("SKY1")),
                   room.getVertices(), room.getSectors(), room.getLineSides(), lines, segs, room.getLeaves(),
                   room.getNodes(), DoomLineBlockGrid(blockWords), DoomSectorReachRejectionTable(1, rejectBytes));
}

#endif
