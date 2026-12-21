#ifndef __VSDK_DOOM_MAP_PERSISTENCE__
#define __VSDK_DOOM_MAP_PERSISTENCE__

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/linealAlgebra/Vector2Di.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMap.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapThing.h"
#include "vsdk/toolkit/io/geometry/doom/wad/WadDirectory.h"

class PersistenceElement;

/**
Reads and writes the lumps of the geometry of a map (VERTEXES, SECTORS,
SIDEDEFS, LINEDEFS, SEGS, SSECTORS, NODES, BLOCKMAP, REJECT) as the model
of environment/geometry/doom.

Each lump is read from, or written to, a PersistenceElement that holds only
that lump. The readers label every lump and every record, so that a
MonitoredPersistenceElement can describe the bytes. A lump whose length is
not a whole number of records ignores its last bytes, as the games do. A
read or a write that fails throws java::IOException.
*/
class DoomMapPersistence
{
  private:
    // Type names of the labels, as the classes are named in VITRAL
    static constexpr const char *THINGS_TYPE = "vsdk.toolkit.environment.geometry.doom.DoomMapThing[]";
    static constexpr const char *THING_TYPE = "vsdk.toolkit.environment.geometry.doom.DoomMapThing";
    static constexpr const char *VERTICES_TYPE = "vsdk.toolkit.common.linealAlgebra.Vector2Di[]";
    static constexpr const char *VERTEX_TYPE = "vsdk.toolkit.common.linealAlgebra.Vector2Di";
    static constexpr const char *SECTORS_TYPE = "vsdk.toolkit.environment.geometry.doom.DoomSector[]";
    static constexpr const char *SECTOR_TYPE = "vsdk.toolkit.environment.geometry.doom.DoomSector";
    static constexpr const char *SIDE_DEFS_TYPE = "vsdk.toolkit.environment.geometry.doom.DoomLineSide[]";
    static constexpr const char *SIDE_DEF_TYPE = "vsdk.toolkit.environment.geometry.doom.DoomLineSide";
    static constexpr const char *LINE_DEFS_TYPE = "vsdk.toolkit.environment.geometry.doom.DoomLine[]";
    static constexpr const char *LINE_DEF_TYPE = "vsdk.toolkit.environment.geometry.doom.DoomLine";
    static constexpr const char *SEGS_TYPE = "vsdk.toolkit.environment.geometry.doom.DoomBspLineSegment[]";
    static constexpr const char *SEG_TYPE = "vsdk.toolkit.environment.geometry.doom.DoomBspLineSegment";
    static constexpr const char *SUB_SECTORS_TYPE = "vsdk.toolkit.environment.geometry.doom.DoomBspLeaf[]";
    static constexpr const char *SUB_SECTOR_TYPE = "vsdk.toolkit.environment.geometry.doom.DoomBspLeaf";
    static constexpr const char *NODES_TYPE = "vsdk.toolkit.environment.geometry.doom.DoomBspNode[]";
    static constexpr const char *NODE_TYPE = "vsdk.toolkit.environment.geometry.doom.DoomBspNode";
    static constexpr const char *POINT_TYPE = "vsdk.toolkit.common.linealAlgebra.Vector2Di";
    static constexpr const char *BOUNDS_TYPE = "vsdk.toolkit.common.linealAlgebra.Bounds2Di";
    static constexpr const char *BLOCK_MAP_TYPE = "vsdk.toolkit.environment.geometry.doom.DoomLineBlockGrid";
    static constexpr const char *BLOCK_MAP_HEADER_TYPE = "blockMapHeader";
    static constexpr const char *BLOCK_MAP_OFFSETS_TYPE = "blockMapOffsets";
    static constexpr const char *BLOCK_MAP_LISTS_TYPE = "blockMapLists";
    static constexpr const char *BLOCK_MAP_LIST_TYPE = "blockMapList";
    static constexpr const char *REJECT_TYPE = "vsdk.toolkit.environment.geometry.doom.DoomSectorReachRejectionTable";

    static void check(int status, const char *what);

    static int readShort(PersistenceElement &in);

    static int readUnsignedShort(PersistenceElement &in);

    static java::String readName(PersistenceElement &in);

    static void writeShort(PersistenceElement &out, int value);

    /**
    The name and null characters up to its size
    */
    static void writeName(PersistenceElement &out, const java::String &name);

    /**
    A box as the NODES lump writes it: top, bottom, left and right, labeled with a name
    */
    static Bounds2Di readBox(PersistenceElement &in, const char *name);

    /**
    A point or a vector of two shorts, labeled with a name
    */
    static Vector2Di readPoint(PersistenceElement &in, const char *name);

    static void writeBox(PersistenceElement &out, const Bounds2Di &box);

    /**
    A lump of a map, read from the element of the whole WAD file
    */
    template <class T>
    static T importLump(PersistenceElement &wad, const WadLump &lump, T (*import)(PersistenceElement &, int));

    /**
    Whether 0 <= index < size; throws java::IOException otherwise
    */
    static void checkIndex(long index, long size, const char *what, long element);

    /**
    The indices that the elements of the map hold are in the lists they refer
    to, and the children of each node are before it (so the tree has no cycles)
    */
    static void checkReferences(const DoomMap &map);

    /**
    Throws java::IOException when the marker is not the one of a map of Doom, Heretic or Strife
    */
    static void checkMap(const WadDirectory &directory, int marker);

  public:
    // Sizes of the records, in bytes
    static constexpr int VERTEX_SIZE = 4;
    static constexpr int SECTOR_SIZE = 26;
    static constexpr int SIDE_DEF_SIZE = 30;
    static constexpr int LINE_DEF_SIZE = 14;
    static constexpr int SEG_SIZE = 12;
    static constexpr int SUB_SECTOR_SIZE = 4;
    static constexpr int NODE_SIZE = 28;
    static constexpr int THING_SIZE = 10;
    // Size of the names of textures and flats
    static constexpr int NAME_SIZE = 8;
    // Position of each lump of a map in the directory of the WAD, after the
    // marker lump that has the name of the map
    static constexpr int THINGS_LUMP = 1;
    static constexpr int LINE_DEFS_LUMP = 2;
    static constexpr int SIDE_DEFS_LUMP = 3;
    static constexpr int VERTEXES_LUMP = 4;
    static constexpr int SEGS_LUMP = 5;
    static constexpr int SUB_SECTORS_LUMP = 6;
    static constexpr int NODES_LUMP = 7;
    static constexpr int SECTORS_LUMP = 8;
    static constexpr int REJECT_LUMP = 9;
    static constexpr int BLOCK_MAP_LUMP = 10;
    // The lump after those of a map of Hexen, which has its scripts
    static constexpr int BEHAVIOR_LUMP = 11;

    /**
    Whether the lump is the marker of a map: the lumps of a map follow it
    */
    static bool isMapMarker(const WadDirectory &directory, int index);
    /**
    The indices of the marker lumps of the maps, in the order of the file
    */
    static java::ArrayList<int> findMaps(const WadDirectory &directory);
    /**
    Reads the map whose marker is the lump `marker` of the directory, from
    the element that holds the whole WAD file (WadArchivePersistence). The
    lumps are in the format of Doom, Heretic and Strife: a map of Hexen (it
    has a BEHAVIOR lump), whose LINEDEFS have another format, throws
    java::IOException, as a map whose elements refer to elements it has not.
    */
    static DoomMap importMap(PersistenceElement &wad, const WadDirectory &directory, int marker,
                             const DoomSkyBackground &sky);
    /**
    The things of the map of the marker; throws java::IOException as importMap
    */
    static java::ArrayList<DoomMapThing> importMapThings(PersistenceElement &wad, const WadDirectory &directory,
                                                         int marker);

    static java::ArrayList<DoomMapThing> importThings(PersistenceElement &in, int length);
    static java::ArrayList<Vector2Di> importVertices(PersistenceElement &in, int length);
    static java::ArrayList<DoomSector> importSectors(PersistenceElement &in, int length);
    static java::ArrayList<DoomLineSide> importSideDefs(PersistenceElement &in, int length);
    static java::ArrayList<DoomLine> importLineDefs(PersistenceElement &in, int length);
    static java::ArrayList<DoomBspLineSegment> importSegs(PersistenceElement &in, int length);
    static java::ArrayList<DoomBspLeaf> importSubSectors(PersistenceElement &in, int length);
    static java::ArrayList<DoomBspNode> importNodes(PersistenceElement &in, int length);
    /**
    The BLOCKMAP lump in its three parts (DoomLineBlockGrid): the header, with
    the origin of the grid and its size in blocks; the offsets, one per block;
    and the lists of lines, each one up to its LIST_END. A lump shorter than a
    header is only words
    */
    static DoomLineBlockGrid importBlockMap(PersistenceElement &in, int length);
    static DoomSectorReachRejectionTable importReject(PersistenceElement &in, int length, int sectorCount);

    static void exportThings(PersistenceElement &out, const java::ArrayList<DoomMapThing> &things);
    static void exportVertices(PersistenceElement &out, const java::ArrayList<Vector2Di> &vertices);
    static void exportSectors(PersistenceElement &out, const java::ArrayList<DoomSector> &sectors);
    static void exportSideDefs(PersistenceElement &out, const java::ArrayList<DoomLineSide> &sides);
    static void exportLineDefs(PersistenceElement &out, const java::ArrayList<DoomLine> &lines);
    static void exportSegs(PersistenceElement &out, const java::ArrayList<DoomBspLineSegment> &segs);
    static void exportSubSectors(PersistenceElement &out, const java::ArrayList<DoomBspLeaf> &subSectors);
    static void exportNodes(PersistenceElement &out, const java::ArrayList<DoomBspNode> &nodes);
    static void exportBlockMap(PersistenceElement &out, const DoomLineBlockGrid &blockMap);
    static void exportReject(PersistenceElement &out, const DoomSectorReachRejectionTable &reject);
};

#endif
