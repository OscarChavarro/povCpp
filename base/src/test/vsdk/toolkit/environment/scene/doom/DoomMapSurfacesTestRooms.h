#ifndef __DOOM_MAP_SURFACES_TEST_ROOMS__
#define __DOOM_MAP_SURFACES_TEST_ROOMS__

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/doom/DoomMap.h"
#include "vsdk/toolkit/media/RGBColorPalette.h"
#include "vsdk/toolkit/media/doom/DoomMapMedia.h"

/**
The map and the images of DoomMapSurfacesTest, which the tests of the other classes that use DoomMapSurfaces share
*/
class DoomMapSurfacesTestRooms
{
  public:
    /**
    A picture of width x height texels, all opaque but the rows from hideFrom
    up to hideTo of the column hidden (every row when hideFrom is 0 and hideTo
    the height)
    */
    static DoomPicture picture(int width, int height, int hidden = -1, int hideFrom = 0, int hideTo = 0);

    /**
    The textures UP (16 x 64), LOW (16 x 32) and MASK (4 x 8: its column 1 is
    transparent, and its column 2 has a hole in the rows 2 and 3), and the
    flats FLOOR and CEIL
    */
    static DoomMapMedia *media();

    /**
    Two rooms split by the line x = 64 from (64, 0) to (64, 128): the room of
    the right (sector 0) has its floor at 0 and its ceiling at 128, the room of
    the left (sector 1) at 16 and 96. The side of sector 0 faces the left room:
    its textures are UP, LOW and the middle texture given, with an offset
    (8, rowOffset). The ceiling of sector 1 may be the sky.
    */
    static DoomMap rooms(int flags, const char *middle, int rowOffset, bool skyAbove);
};

inline DoomPicture DoomMapSurfacesTestRooms::picture(int width, int height, int hidden, int hideFrom, int hideTo)
{
    java::ArrayList<unsigned char> indexes;
    java::ArrayList<unsigned char> opaque;
    for (int y = 0; y < height; y++)
    {
        for (int x = 0; x < width; x++)
        {
            indexes.add(1);
            opaque.add(x == hidden && y >= hideFrom && y < hideTo ? 0 : 1);
        }
    }
    return DoomPicture(width, height, 0, 0, indexes, opaque);
}

inline DoomMapMedia *DoomMapSurfacesTestRooms::media()
{
    java::ArrayList<java::String> textureNames;
    java::ArrayList<DoomPicture> textures;
    textureNames.add("UP");
    textures.add(picture(16, 64));
    textureNames.add("LOW");
    textures.add(picture(16, 32));
    textureNames.add("MASK");
    const DoomPicture hidden = picture(4, 8, 1, 0, 8);
    java::ArrayList<unsigned char> indexes;
    java::ArrayList<unsigned char> opaque;
    for (int y = 0; y < 8; y++)
    {
        for (int x = 0; x < 4; x++)
        {
            indexes.add(1);
            opaque.add(hidden.isOpaque(x, y) && !(x == 2 && (y == 2 || y == 3)) ? 1 : 0);
        }
    }
    textures.add(DoomPicture(4, 8, 0, 0, indexes, opaque));
    java::ArrayList<java::String> flatNames;
    java::ArrayList<DoomPicture> flats;
    flatNames.add("FLOOR");
    flats.add(picture(64, 64));
    flatNames.add("CEIL");
    flats.add(picture(64, 64));
    return new DoomMapMedia(new RGBColorPalette(), textureNames, textures, flatNames, flats, picture(256, 128));
}

inline DoomMap DoomMapSurfacesTestRooms::rooms(int flags, const char *middle, int rowOffset, bool skyAbove)
{
    java::ArrayList<Vector2Di> vertices;
    vertices.add(Vector2Di(0, 0));
    vertices.add(Vector2Di(64, 0));
    vertices.add(Vector2Di(128, 0));
    vertices.add(Vector2Di(128, 128));
    vertices.add(Vector2Di(64, 128));
    vertices.add(Vector2Di(0, 128));
    java::ArrayList<DoomSector> sectors;
    sectors.add(DoomSector(0, 128, java::String("FLOOR"), java::String(skyAbove ? "F_SKY1" : "CEIL"), 160, 0, 0));
    sectors.add(DoomSector(16, 96, java::String("FLOOR"), java::String(skyAbove ? "F_SKY1" : "CEIL"), 160, 0, 0));
    java::ArrayList<DoomLineSide> sides;
    sides.add(DoomLineSide(Vector2Di(8, rowOffset), java::String("UP"), java::String("LOW"), java::String(middle), 0));
    sides.add(DoomLineSide(Vector2Di(0, 0), java::String("-"), java::String("-"), java::String("-"), 1));
    java::ArrayList<DoomLine> lines;
    lines.add(DoomLine(1, 4, DoomLineFlagUtil::getMask(DoomLineFlag::TWO_SIDED) | flags, 0, 0, 0, 1));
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
    java::ArrayList<unsigned char> rejectBytes;
    return DoomMap(java::String("TEST"), DoomSkyBackground(java::String("F_SKY1"), java::String("SKY1")), vertices,
                   sectors, sides, lines, segs, subSectors, nodes, DoomLineBlockGrid(blockWords),
                   DoomSectorReachRejectionTable(2, rejectBytes));
}

#endif
