#include <cstring>

#include "java/io/IOException.h"
#include "java/lang/Math.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/common/linealAlgebra/Bounds2Di.h"
#include "vsdk/toolkit/io/PersistenceElement.h"
#include "vsdk/toolkit/io/geometry/doom/DoomMapPersistence.h"

constexpr const char *DoomMapPersistence::THINGS_TYPE;
constexpr const char *DoomMapPersistence::THING_TYPE;
constexpr const char *DoomMapPersistence::VERTICES_TYPE;
constexpr const char *DoomMapPersistence::VERTEX_TYPE;
constexpr const char *DoomMapPersistence::SECTORS_TYPE;
constexpr const char *DoomMapPersistence::SECTOR_TYPE;
constexpr const char *DoomMapPersistence::SIDE_DEFS_TYPE;
constexpr const char *DoomMapPersistence::SIDE_DEF_TYPE;
constexpr const char *DoomMapPersistence::LINE_DEFS_TYPE;
constexpr const char *DoomMapPersistence::LINE_DEF_TYPE;
constexpr const char *DoomMapPersistence::SEGS_TYPE;
constexpr const char *DoomMapPersistence::SEG_TYPE;
constexpr const char *DoomMapPersistence::SUB_SECTORS_TYPE;
constexpr const char *DoomMapPersistence::SUB_SECTOR_TYPE;
constexpr const char *DoomMapPersistence::NODES_TYPE;
constexpr const char *DoomMapPersistence::NODE_TYPE;
constexpr const char *DoomMapPersistence::POINT_TYPE;
constexpr const char *DoomMapPersistence::BOUNDS_TYPE;
constexpr const char *DoomMapPersistence::BLOCK_MAP_TYPE;
constexpr const char *DoomMapPersistence::BLOCK_MAP_HEADER_TYPE;
constexpr const char *DoomMapPersistence::BLOCK_MAP_OFFSETS_TYPE;
constexpr const char *DoomMapPersistence::BLOCK_MAP_LISTS_TYPE;
constexpr const char *DoomMapPersistence::BLOCK_MAP_LIST_TYPE;
constexpr const char *DoomMapPersistence::REJECT_TYPE;

constexpr int DoomMapPersistence::VERTEX_SIZE;
constexpr int DoomMapPersistence::SECTOR_SIZE;
constexpr int DoomMapPersistence::SIDE_DEF_SIZE;
constexpr int DoomMapPersistence::LINE_DEF_SIZE;
constexpr int DoomMapPersistence::SEG_SIZE;
constexpr int DoomMapPersistence::SUB_SECTOR_SIZE;
constexpr int DoomMapPersistence::NODE_SIZE;
constexpr int DoomMapPersistence::THING_SIZE;
constexpr int DoomMapPersistence::NAME_SIZE;
constexpr int DoomMapPersistence::THINGS_LUMP;
constexpr int DoomMapPersistence::LINE_DEFS_LUMP;
constexpr int DoomMapPersistence::SIDE_DEFS_LUMP;
constexpr int DoomMapPersistence::VERTEXES_LUMP;
constexpr int DoomMapPersistence::SEGS_LUMP;
constexpr int DoomMapPersistence::SUB_SECTORS_LUMP;
constexpr int DoomMapPersistence::NODES_LUMP;
constexpr int DoomMapPersistence::SECTORS_LUMP;
constexpr int DoomMapPersistence::REJECT_LUMP;
constexpr int DoomMapPersistence::BLOCK_MAP_LUMP;

void DoomMapPersistence::check(int status, const char *what)
{
    if (status != PERSISTENCE_OK)
    {
        throw java::IOException(java::String("DoomMapPersistence: can not ") + what + " (status " +
                                java::String::valueOf(static_cast<long>(status)) + ")");
    }
}

int DoomMapPersistence::readShort(PersistenceElement &in)
{
    int value = 0;
    check(in.readInt16LE(&value), "read a map lump");
    return value;
}

int DoomMapPersistence::readUnsignedShort(PersistenceElement &in)
{
    int value = 0;
    check(in.readUInt16LE(&value), "read a map lump");
    return value;
}

java::String DoomMapPersistence::readName(PersistenceElement &in)
{
    java::String name;
    check(in.readFixedSizeAsciiString(DoomMapPersistence::NAME_SIZE, &name), "read a map lump");
    return name;
}

void DoomMapPersistence::writeShort(PersistenceElement &out, int value)
{
    check(out.writeInt16LE(value), "write a map lump");
}

void DoomMapPersistence::writeName(PersistenceElement &out, const java::String &name)
{
    unsigned char bytes[DoomMapPersistence::NAME_SIZE] = {};
    const int length = name.length() < DoomMapPersistence::NAME_SIZE ? name.length() : DoomMapPersistence::NAME_SIZE;
    memcpy(bytes, name.c_str(), length);
    check(out.writeBytes(bytes, 0, DoomMapPersistence::NAME_SIZE), "write a map lump");
}

Bounds2Di DoomMapPersistence::readBox(PersistenceElement &in, const char *name)
{
    PersistenceLabel *label = in.startLabel(BOUNDS_TYPE, name);
    const int top = readShort(in);
    const int bottom = readShort(in);
    const int left = readShort(in);
    const int right = readShort(in);
    in.endLabel(label);
    return Bounds2Di(Vector2Di(left, bottom), Vector2Di(right, top));
}

Vector2Di DoomMapPersistence::readPoint(PersistenceElement &in, const char *name)
{
    PersistenceLabel *label = in.startLabel(POINT_TYPE, name);
    const int x = readShort(in);
    const int y = readShort(in);
    in.endLabel(label);
    return Vector2Di(x, y);
}

void DoomMapPersistence::writeBox(PersistenceElement &out, const Bounds2Di &box)
{
    writeShort(out, box.getMaximum().y());
    writeShort(out, box.getMinimum().y());
    writeShort(out, box.getMinimum().x());
    writeShort(out, box.getMaximum().x());
}

template <class T>
T DoomMapPersistence::importLump(PersistenceElement &wad, const WadLump &lump, T (*import)(PersistenceElement &, int))
{
    check(wad.seek(lump.getPosition()), "seek a map lump");
    return import(wad, lump.getSize());
}

void DoomMapPersistence::checkIndex(long index, long size, const char *what, long element)
{
    if (index < 0 || index >= size)
    {
        throw java::IOException(java::String("DoomMapPersistence: ") + what + " " + java::String::valueOf(element) +
                                " refers to " + java::String::valueOf(index) + " of " + java::String::valueOf(size));
    }
}

void DoomMapPersistence::checkReferences(const DoomMap &map)
{
    const long vertices = map.getVertices().size();
    for (int i = 0; i < map.getLines().size(); i++)
    {
        const DoomLine &line = map.getLines().get(i);
        checkIndex(line.getStartVertex(), vertices, "line", i);
        checkIndex(line.getEndVertex(), vertices, "line", i);
        for (int side = 0; side < 2; side++)
        {
            if (line.hasSide(side))
            {
                checkIndex(line.getSide(side), map.getLineSides().size(), "line", i);
            }
        }
    }
    for (int i = 0; i < map.getLineSides().size(); i++)
    {
        checkIndex(map.getLineSides().get(i).getSector(), map.getSectors().size(), "side", i);
    }
    for (int i = 0; i < map.getLineSegments().size(); i++)
    {
        const DoomBspLineSegment &seg = map.getLineSegments().get(i);
        checkIndex(seg.getStartVertex(), vertices, "seg", i);
        checkIndex(seg.getEndVertex(), vertices, "seg", i);
        checkIndex(seg.getLine(), map.getLines().size(), "seg", i);
        checkIndex(seg.getSide(), 2, "seg", i);
        // The side of the line that the seg runs along
        checkIndex(map.getLines().get(seg.getLine()).getSide(seg.getSide()), map.getLineSides().size(), "seg",
                   i);
    }
    for (int i = 0; i < map.getLeaves().size(); i++)
    {
        const DoomBspLeaf &subSector = map.getLeaves().get(i);
        checkIndex(subSector.getLineSegmentCount() - 1, map.getLineSegments().size(), "sub sector", i);
        checkIndex(subSector.getFirstLineSegment() + subSector.getLineSegmentCount() - 1, map.getLineSegments().size(),
                   "sub sector", i);
    }
    for (int i = 0; i < map.getNodes().size(); i++)
    {
        for (int side = 0; side < 2; side++)
        {
            const int child = map.getNodes().get(i).getChild(side);
            if (DoomBspNode::isLeaf(child))
            {
                checkIndex(DoomBspNode::indexOf(child), map.getLeaves().size(), "node", i);
            }
            else
            {
                checkIndex(child, i, "node", i);
            }
        }
    }
}

bool DoomMapPersistence::isMapMarker(const WadDirectory &directory, int index)
{
    return index >= 0 && index + BLOCK_MAP_LUMP < directory.getLumpCount() &&
           directory.getLump(index + THINGS_LUMP).getName().equals("THINGS");
}

java::ArrayList<int> DoomMapPersistence::findMaps(const WadDirectory &directory)
{
    java::ArrayList<int> maps;
    for (int i = 0; i < directory.getLumpCount(); i++)
    {
        if (isMapMarker(directory, i))
        {
            maps.add(i);
        }
    }
    return maps;
}

void DoomMapPersistence::checkMap(const WadDirectory &directory, int marker)
{
    if (!DoomMapPersistence::isMapMarker(directory, marker))
    {
        throw java::IOException(java::String("DoomMapPersistence: no map at lump ") +
                                java::String::valueOf(static_cast<long>(marker)));
    }
    if (marker + DoomMapPersistence::BEHAVIOR_LUMP < directory.getLumpCount() &&
        directory.getLump(marker + DoomMapPersistence::BEHAVIOR_LUMP).getName().equalsIgnoreCase("BEHAVIOR"))
    {
        throw java::IOException(java::String("DoomMapPersistence: ") + directory.getLump(marker).getName() +
                                " is a map of Hexen, whose lines are not read yet");
    }
}

DoomMap DoomMapPersistence::importMap(PersistenceElement &wad, const WadDirectory &directory, int marker,
                                      const DoomSkyBackground &sky)
{
    checkMap(directory, marker);
    const java::ArrayList<DoomLine> lines =
        importLump(wad, directory.getLump(marker + LINE_DEFS_LUMP), &importLineDefs);
    const java::ArrayList<DoomLineSide> sides =
        importLump(wad, directory.getLump(marker + SIDE_DEFS_LUMP), &importSideDefs);
    const java::ArrayList<Vector2Di> vertices =
        importLump(wad, directory.getLump(marker + VERTEXES_LUMP), &importVertices);
    const java::ArrayList<DoomBspLineSegment> segs =
        importLump(wad, directory.getLump(marker + SEGS_LUMP), &importSegs);
    const java::ArrayList<DoomBspLeaf> subSectors =
        importLump(wad, directory.getLump(marker + SUB_SECTORS_LUMP), &importSubSectors);
    const java::ArrayList<DoomBspNode> nodes = importLump(wad, directory.getLump(marker + NODES_LUMP), &importNodes);
    const java::ArrayList<DoomSector> sectors =
        importLump(wad, directory.getLump(marker + SECTORS_LUMP), &importSectors);

    const WadLump &rejectLump = directory.getLump(marker + REJECT_LUMP);
    check(wad.seek(rejectLump.getPosition()), "seek a map lump");
    const DoomSectorReachRejectionTable reject =
        importReject(wad, rejectLump.getSize(), static_cast<int>(sectors.size()));

    const DoomLineBlockGrid blockMap = importLump(wad, directory.getLump(marker + BLOCK_MAP_LUMP), &importBlockMap);

    const DoomMap map(directory.getLump(marker).getName(), sky, vertices, sectors, sides, lines, segs, subSectors,
                      nodes, blockMap, reject);
    checkReferences(map);
    return map;
}

java::ArrayList<DoomMapThing> DoomMapPersistence::importMapThings(PersistenceElement &wad,
                                                                  const WadDirectory &directory, int marker)
{
    checkMap(directory, marker);
    return importLump(wad, directory.getLump(marker + THINGS_LUMP), &importThings);
}

java::ArrayList<DoomMapThing> DoomMapPersistence::importThings(PersistenceElement &in, int length)
{
    const int count = length / THING_SIZE;
    java::ArrayList<DoomMapThing> things(count);
    PersistenceLabel *lumpLabel = in.startLabel(THINGS_TYPE, "things");
    for (int i = 0; i < count; i++)
    {
        PersistenceLabel *label = in.startLabel(THING_TYPE, "thing");
        const int x = readShort(in);
        const int y = readShort(in);
        const int angle = readShort(in);
        const int type = readShort(in);
        const int flags = readShort(in);
        things.add(DoomMapThing(Vector2Di(x, y), angle, type, flags));
        in.endLabel(label);
    }
    in.endLabel(lumpLabel);
    return things;
}

java::ArrayList<Vector2Di> DoomMapPersistence::importVertices(PersistenceElement &in, int length)
{
    const int count = length / VERTEX_SIZE;
    java::ArrayList<Vector2Di> vertices(count);
    PersistenceLabel *lumpLabel = in.startLabel(VERTICES_TYPE, "vertices");
    for (int i = 0; i < count; i++)
    {
        PersistenceLabel *label = in.startLabel(VERTEX_TYPE, "vertex");
        const int x = readShort(in);
        const int y = readShort(in);
        vertices.add(Vector2Di(x, y));
        in.endLabel(label);
    }
    in.endLabel(lumpLabel);
    return vertices;
}

java::ArrayList<DoomSector> DoomMapPersistence::importSectors(PersistenceElement &in, int length)
{
    const int count = length / SECTOR_SIZE;
    java::ArrayList<DoomSector> sectors(count);
    PersistenceLabel *lumpLabel = in.startLabel(SECTORS_TYPE, "sectors");
    for (int i = 0; i < count; i++)
    {
        PersistenceLabel *label = in.startLabel(SECTOR_TYPE, "sector");
        const int floorHeight = readShort(in);
        const int ceilingHeight = readShort(in);
        const java::String floorFlat = readName(in);
        const java::String ceilingFlat = readName(in);
        const int lightLevel = readShort(in);
        const int special = readShort(in);
        const int tag = readShort(in);
        sectors.add(DoomSector(floorHeight, ceilingHeight, floorFlat, ceilingFlat, lightLevel, special, tag));
        in.endLabel(label);
    }
    in.endLabel(lumpLabel);
    return sectors;
}

java::ArrayList<DoomLineSide> DoomMapPersistence::importSideDefs(PersistenceElement &in, int length)
{
    const int count = length / SIDE_DEF_SIZE;
    java::ArrayList<DoomLineSide> sides(count);
    PersistenceLabel *lumpLabel = in.startLabel(SIDE_DEFS_TYPE, "sideDefs");
    for (int i = 0; i < count; i++)
    {
        PersistenceLabel *label = in.startLabel(SIDE_DEF_TYPE, "sideDef");
        const int x = readShort(in);
        const int y = readShort(in);
        const java::String upper = readName(in);
        const java::String lower = readName(in);
        const java::String middle = readName(in);
        const int sector = readShort(in);
        sides.add(DoomLineSide(Vector2Di(x, y), upper, lower, middle, sector));
        in.endLabel(label);
    }
    in.endLabel(lumpLabel);
    return sides;
}

java::ArrayList<DoomLine> DoomMapPersistence::importLineDefs(PersistenceElement &in, int length)
{
    const int count = length / LINE_DEF_SIZE;
    java::ArrayList<DoomLine> lines(count);
    PersistenceLabel *lumpLabel = in.startLabel(LINE_DEFS_TYPE, "lineDefs");
    for (int i = 0; i < count; i++)
    {
        PersistenceLabel *label = in.startLabel(LINE_DEF_TYPE, "lineDef");
        const int startVertex = readShort(in);
        const int endVertex = readShort(in);
        const int flags = readShort(in);
        const int special = readShort(in);
        const int tag = readShort(in);
        const int frontSide = readShort(in);
        const int backSide = readShort(in);
        lines.add(DoomLine(startVertex, endVertex, flags, special, tag, frontSide, backSide));
        in.endLabel(label);
    }
    in.endLabel(lumpLabel);
    return lines;
}

java::ArrayList<DoomBspLineSegment> DoomMapPersistence::importSegs(PersistenceElement &in, int length)
{
    const int count = length / SEG_SIZE;
    java::ArrayList<DoomBspLineSegment> segs(count);
    PersistenceLabel *lumpLabel = in.startLabel(SEGS_TYPE, "segs");
    for (int i = 0; i < count; i++)
    {
        PersistenceLabel *label = in.startLabel(SEG_TYPE, "seg");
        const int startVertex = readShort(in);
        const int endVertex = readShort(in);
        const int angle = readShort(in);
        const int lineDef = readShort(in);
        const int side = readShort(in);
        const int offset = readShort(in);
        segs.add(DoomBspLineSegment(startVertex, endVertex, angle, lineDef, side, offset));
        in.endLabel(label);
    }
    in.endLabel(lumpLabel);
    return segs;
}

java::ArrayList<DoomBspLeaf> DoomMapPersistence::importSubSectors(PersistenceElement &in, int length)
{
    const int count = length / SUB_SECTOR_SIZE;
    java::ArrayList<DoomBspLeaf> subSectors(count);
    PersistenceLabel *lumpLabel = in.startLabel(SUB_SECTORS_TYPE, "subSectors");
    for (int i = 0; i < count; i++)
    {
        PersistenceLabel *label = in.startLabel(SUB_SECTOR_TYPE, "subSector");
        const int segCount = readShort(in);
        const int firstSeg = readShort(in);
        subSectors.add(DoomBspLeaf(segCount, firstSeg));
        in.endLabel(label);
    }
    in.endLabel(lumpLabel);
    return subSectors;
}

java::ArrayList<DoomBspNode> DoomMapPersistence::importNodes(PersistenceElement &in, int length)
{
    const int count = length / NODE_SIZE;
    java::ArrayList<DoomBspNode> nodes(count);
    PersistenceLabel *lumpLabel = in.startLabel(NODES_TYPE, "nodes");
    for (int i = 0; i < count; i++)
    {
        PersistenceLabel *label = in.startLabel(NODE_TYPE, "node");
        const Vector2Di partitionOrigin = readPoint(in, "partitionOrigin");
        const Vector2Di partitionDirection = readPoint(in, "partitionDirection");
        const Bounds2Di rightBounds = readBox(in, "rightBounds");
        const Bounds2Di leftBounds = readBox(in, "leftBounds");
        const int rightChild = readUnsignedShort(in);
        const int leftChild = readUnsignedShort(in);
        nodes.add(DoomBspNode(partitionOrigin, partitionDirection, rightBounds, leftBounds, rightChild, leftChild));
        in.endLabel(label);
    }
    in.endLabel(lumpLabel);
    return nodes;
}

DoomLineBlockGrid DoomMapPersistence::importBlockMap(PersistenceElement &in, int length)
{
    const int count = length / 2;
    java::ArrayList<short> words(count);
    PersistenceLabel *label = in.startLabel(BLOCK_MAP_TYPE, "blockMap");
    if (count < DoomLineBlockGrid::HEADER_WORDS)
    {
        for (int i = 0; i < count; i++)
        {
            const int word = readShort(in);
            words.add(static_cast<short>(word));
        }
        in.endLabel(label);
        return DoomLineBlockGrid(words);
    }

    PersistenceLabel *headerLabel = in.startLabel(BLOCK_MAP_HEADER_TYPE, "header");
    const Vector2Di origin = readPoint(in, "origin");
    const int columns = readShort(in);
    const int rows = readShort(in);
    in.endLabel(headerLabel);
    words.add(static_cast<short>(origin.x()));
    words.add(static_cast<short>(origin.y()));
    words.add(static_cast<short>(columns));
    words.add(static_cast<short>(rows));

    const int blockCount = java::Math::min(java::Math::max(0, columns) * java::Math::max(0, rows),
                                           count - DoomLineBlockGrid::HEADER_WORDS);
    PersistenceLabel *offsetsLabel = in.startLabel(BLOCK_MAP_OFFSETS_TYPE, "offsets");
    for (int i = 0; i < blockCount; i++)
    {
        const int offset = readShort(in);
        words.add(static_cast<short>(offset));
    }
    in.endLabel(offsetsLabel);

    PersistenceLabel *listsLabel = in.startLabel(BLOCK_MAP_LISTS_TYPE, "lists");
    while (words.size() < count)
    {
        PersistenceLabel *listLabel = in.startLabel(BLOCK_MAP_LIST_TYPE, "list");
        bool ended = false;
        while (!ended && words.size() < count)
        {
            const int line = readShort(in);
            words.add(static_cast<short>(line));
            ended = line == DoomLineBlockGrid::LIST_END;
        }
        in.endLabel(listLabel);
    }
    in.endLabel(listsLabel);
    in.endLabel(label);
    return DoomLineBlockGrid(words);
}

DoomSectorReachRejectionTable DoomMapPersistence::importReject(PersistenceElement &in, int length, int sectorCount)
{
    // The bits are one matrix, not records: one read of the whole lump
    const int count = length > 0 ? length : 0;
    java::ArrayList<unsigned char> bytes(count);
    for (int i = 0; i < count; i++)
    {
        bytes.add(0);
    }
    PersistenceLabel *label = in.startLabel(REJECT_TYPE, "reject");
    const int status = count == 0 ? PERSISTENCE_OK : in.readBytes(&bytes.get(0), 0, count);
    in.endLabel(label);
    check(status, "read a map lump");
    return DoomSectorReachRejectionTable(sectorCount, bytes);
}

void DoomMapPersistence::exportThings(PersistenceElement &out, const java::ArrayList<DoomMapThing> &things)
{
    for (int i = 0; i < things.size(); i++)
    {
        const DoomMapThing &thing = things.get(i);
        writeShort(out, thing.getPosition().x());
        writeShort(out, thing.getPosition().y());
        writeShort(out, thing.getAngle());
        writeShort(out, thing.getType());
        writeShort(out, thing.getFlags());
    }
}

void DoomMapPersistence::exportVertices(PersistenceElement &out, const java::ArrayList<Vector2Di> &vertices)
{
    for (int i = 0; i < vertices.size(); i++)
    {
        writeShort(out, vertices.get(i).x());
        writeShort(out, vertices.get(i).y());
    }
}

void DoomMapPersistence::exportSectors(PersistenceElement &out, const java::ArrayList<DoomSector> &sectors)
{
    for (int i = 0; i < sectors.size(); i++)
    {
        const DoomSector &sector = sectors.get(i);
        writeShort(out, sector.getFloorHeight());
        writeShort(out, sector.getCeilingHeight());
        writeName(out, sector.getFloorFlat());
        writeName(out, sector.getCeilingFlat());
        writeShort(out, sector.getLightLevel());
        writeShort(out, sector.getSpecial());
        writeShort(out, sector.getTag());
    }
}

void DoomMapPersistence::exportSideDefs(PersistenceElement &out, const java::ArrayList<DoomLineSide> &sides)
{
    for (int i = 0; i < sides.size(); i++)
    {
        const DoomLineSide &side = sides.get(i);
        writeShort(out, side.getTextureOffset().x());
        writeShort(out, side.getTextureOffset().y());
        writeName(out, side.getUpperTexture());
        writeName(out, side.getLowerTexture());
        writeName(out, side.getMiddleTexture());
        writeShort(out, side.getSector());
    }
}

void DoomMapPersistence::exportLineDefs(PersistenceElement &out, const java::ArrayList<DoomLine> &lines)
{
    for (int i = 0; i < lines.size(); i++)
    {
        const DoomLine &line = lines.get(i);
        writeShort(out, line.getStartVertex());
        writeShort(out, line.getEndVertex());
        writeShort(out, line.getFlags());
        writeShort(out, line.getSpecial());
        writeShort(out, line.getTag());
        writeShort(out, line.getFrontSide());
        writeShort(out, line.getBackSide());
    }
}

void DoomMapPersistence::exportSegs(PersistenceElement &out, const java::ArrayList<DoomBspLineSegment> &segs)
{
    for (int i = 0; i < segs.size(); i++)
    {
        const DoomBspLineSegment &seg = segs.get(i);
        writeShort(out, seg.getStartVertex());
        writeShort(out, seg.getEndVertex());
        writeShort(out, seg.getAngle());
        writeShort(out, seg.getLine());
        writeShort(out, seg.getSide());
        writeShort(out, seg.getOffset());
    }
}

void DoomMapPersistence::exportSubSectors(PersistenceElement &out, const java::ArrayList<DoomBspLeaf> &subSectors)
{
    for (int i = 0; i < subSectors.size(); i++)
    {
        writeShort(out, subSectors.get(i).getLineSegmentCount());
        writeShort(out, subSectors.get(i).getFirstLineSegment());
    }
}

void DoomMapPersistence::exportNodes(PersistenceElement &out, const java::ArrayList<DoomBspNode> &nodes)
{
    for (int i = 0; i < nodes.size(); i++)
    {
        const DoomBspNode &node = nodes.get(i);
        writeShort(out, node.getPartitionOrigin().x());
        writeShort(out, node.getPartitionOrigin().y());
        writeShort(out, node.getPartitionDirection().x());
        writeShort(out, node.getPartitionDirection().y());
        writeBox(out, node.getRightBounds());
        writeBox(out, node.getLeftBounds());
        writeShort(out, node.getRightChild());
        writeShort(out, node.getLeftChild());
    }
}

void DoomMapPersistence::exportBlockMap(PersistenceElement &out, const DoomLineBlockGrid &blockMap)
{
    for (int i = 0; i < blockMap.getWords().size(); i++)
    {
        writeShort(out, blockMap.getWords().get(i));
    }
}

void DoomMapPersistence::exportReject(PersistenceElement &out, const DoomSectorReachRejectionTable &reject)
{
    for (int i = 0; i < reject.getBytes().size(); i++)
    {
        check(out.writeInt8(reject.getBytes().get(i)), "write a map lump");
    }
}
