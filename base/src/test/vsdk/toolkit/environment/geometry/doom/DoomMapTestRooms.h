#ifndef __DOOM_MAP_TEST_ROOMS__
#define __DOOM_MAP_TEST_ROOMS__

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/doom/DoomMap.h"

/**
The two rooms of DoomMapTest: the left one goes from 0 to 128 and the right one from -16 to 96
*/
inline DoomMap twoRooms()
{
    java::ArrayList<Vector2Di> vertices;
    vertices.add(Vector2Di(0, 0));
    vertices.add(Vector2Di(64, 0));
    vertices.add(Vector2Di(128, 0));
    vertices.add(Vector2Di(128, 128));
    vertices.add(Vector2Di(64, 128));
    vertices.add(Vector2Di(0, 128));
    java::ArrayList<DoomSector> sectors;
    sectors.add(DoomSector(0, 128, java::String("FLOOR4_8"), java::String("F_SKY1"), 160, 0, 0));
    sectors.add(DoomSector(-16, 96, java::String("NUKAGE1"), java::String("CEIL3_5"), 255, 7, 3));
    java::ArrayList<DoomLineSide> sides;
    sides.add(DoomLineSide(Vector2Di(0, 0), java::String("-"), java::String("STEP1"), java::String("-"), 1));
    sides.add(DoomLineSide(Vector2Di(8, -4), java::String("-"), java::String("-"), java::String("-"), 0));
    java::ArrayList<DoomLine> lines;
    lines.add(DoomLine(1, 4, 4, 0, 0, 0, 1));
    java::ArrayList<DoomBspLineSegment> segs;
    segs.add(DoomBspLineSegment(1, 4, 0x4000, 0, 0, 0));
    segs.add(DoomBspLineSegment(4, 1, -0x4000, 0, 1, 0));
    java::ArrayList<DoomBspLeaf> subSectors;
    subSectors.add(DoomBspLeaf(1, 0));
    subSectors.add(DoomBspLeaf(1, 1));
    java::ArrayList<DoomBspNode> nodes;
    nodes.add(DoomBspNode(Vector2Di(64, 0), Vector2Di(0, 128), Bounds2Di(Vector2Di(64, 0), Vector2Di(128, 128)),
                          Bounds2Di(Vector2Di(0, 0), Vector2Di(64, 128)), 0 | DoomBspNode::LEAF_FLAG,
                          1 | DoomBspNode::LEAF_FLAG));
    java::ArrayList<short> blockWords;
    const short words[] = { 0, 0, 1, 1, 5, 0, 0, -1 };
    for (int i = 0; i < 8; i++)
    {
        blockWords.add(words[i]);
    }
    java::ArrayList<unsigned char> rejectBytes;
    rejectBytes.add(0x06);
    return DoomMap(java::String("E1M1"), DoomSkyBackground(java::String("F_SKY1"), java::String("SKY1")), vertices,
                   sectors, sides, lines, segs, subSectors, nodes, DoomLineBlockGrid(blockWords),
                   DoomSectorReachRejectionTable(2, rejectBytes));
}

#endif
