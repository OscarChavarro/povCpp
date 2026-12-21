#include <gtest/gtest.h>
#include <cstring>

#include "java/io/ByteArrayOutputStream.h"
#include "java/io/IOException.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/doom/DoomBspTree.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapThing.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapThingType.h"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/geometry/doom/wad/WadArchivePersistence.h"
#include "vsdk/toolkit/io/geometry/doom/DoomMapPersistence.h"
#include "vsdk/toolkit/io/geometry/doom/wad/DoomTestWads.h"

/**
The tests of DoomMapPersistence, with their helpers.
*/
class DoomMapPersistenceTest : public ::testing::Test
{
  protected:
    /**
    A lump of a WAD file: its name and its bytes
    */
    class TestLump
    {
      private:
        java::String name;
        java::ArrayList<unsigned char> bytes;

      public:
        // Only used by ArrayList
        TestLump();
        TestLump(const java::String &inName, const java::ArrayList<unsigned char> &inBytes);
        const java::String &getName() const;
        const java::ArrayList<unsigned char> &getBytes() const;
        int getLength() const;
        const unsigned char *getData() const;
    };

    /**
    Every lump of a WAD file of the tests, read with the directory of the file
    */
    static java::ArrayList<TestLump> readWad(const char *fileName);

    static bool isMap(const java::ArrayList<TestLump> &lumps, int i);

    /**
    Reads a lump with `import`, writes it back with `write` and compares the bytes
    */
    template <class T>
    static void expectRoundTrip(const TestLump &lump, T (*import)(PersistenceElement &, int),
                                void (*write)(PersistenceElement &, const T &), int recordSize,
                                const java::String &where);

    static void expectRejectRoundTrip(const TestLump &lump, int sectorCount, const java::String &where);

    /**
    The lump with zeros after the end of the texture names of each record (at nameOffsets, 8 bytes each): a name
    ends at its first null character, and some side definitions of E4M7 of The Ultimate Doom have bytes of the
    memory of the editor after it
    */
    static TestLump withCleanNames(const TestLump &lump, int recordSize, const int *nameOffsets, int nameCount);

    static void blockMapExport(PersistenceElement &out, const DoomLineBlockGrid &blockMap);

    /**
    Every map of a WAD: each geometry lump is written back as it was read
    */
    static int expectMapsRoundTrip(const char *fileName);

    /**
    The element of a WAD file of the tests, or null when it is not there
    */
    static FilePersistenceElement *openWad(const char *fileName);
};

inline DoomMapPersistenceTest::TestLump::TestLump()
    : name(), bytes()
{
}

inline DoomMapPersistenceTest::TestLump::TestLump(const java::String &inName,
                                                   const java::ArrayList<unsigned char> &inBytes)
    : name(inName), bytes(inBytes)
{
}

inline const java::String &DoomMapPersistenceTest::TestLump::getName() const
{
    return name;
}

inline const java::ArrayList<unsigned char> &DoomMapPersistenceTest::TestLump::getBytes() const
{
    return bytes;
}

inline int DoomMapPersistenceTest::TestLump::getLength() const
{
    return static_cast<int>(bytes.size());
}

inline const unsigned char *DoomMapPersistenceTest::TestLump::getData() const
{
    return bytes.size() > 0 ? &bytes.get(0) : nullptr;
}

java::ArrayList<DoomMapPersistenceTest::TestLump> DoomMapPersistenceTest::readWad(const char *fileName)
{
    java::ArrayList<TestLump> lumps;
    const java::String path = DoomTestWads::pathOf(fileName);
    FilePersistenceElement *in = FilePersistenceElement::open(path.c_str(), FilePersistenceElement::OPEN_READ);
    if (in == nullptr)
    {
        return lumps;
    }
    const WadDirectory directory = WadArchivePersistence::importDirectory(*in);
    for (int i = 0; i < directory.getLumpCount(); i++)
    {
        const WadLump &lump = directory.getLump(i);
        lumps.add(TestLump(lump.getName(), WadArchivePersistence::importLump(*in, lump)));
    }
    in->close();
    delete in;
    return lumps;
}

bool DoomMapPersistenceTest::isMap(const java::ArrayList<TestLump> &lumps, int i)
{
    return i + 10 < lumps.size() && lumps.get(i + DoomMapPersistence::THINGS_LUMP).getName().equals("THINGS");
}

template <class T>
void DoomMapPersistenceTest::expectRoundTrip(const TestLump &lump, T (*import)(PersistenceElement &, int),
                                              void (*write)(PersistenceElement &, const T &), int recordSize,
                                              const java::String &where)
{
    FilePersistenceElement *in = FilePersistenceElement::ofBytes(lump.getData(), lump.getLength());
    const T model = import(*in, lump.getLength());
    delete in;
    java::ByteArrayOutputStream bytes;
    FilePersistenceElement out(&bytes);
    write(out, model);
    const int length = lump.getLength() - lump.getLength() % recordSize;
    ASSERT_EQ(bytes.size(), length) << where.c_str();
    EXPECT_EQ(0, memcmp(bytes.toByteArray(), lump.getData(), length)) << where.c_str();
}

void DoomMapPersistenceTest::expectRejectRoundTrip(const TestLump &lump, int sectorCount, const java::String &where)
{
    FilePersistenceElement *in = FilePersistenceElement::ofBytes(lump.getData(), lump.getLength());
    const DoomSectorReachRejectionTable reject = DoomMapPersistence::importReject(*in, lump.getLength(), sectorCount);
    delete in;
    java::ByteArrayOutputStream bytes;
    FilePersistenceElement out(&bytes);
    DoomMapPersistence::exportReject(out, reject);
    ASSERT_EQ(bytes.size(), lump.getLength()) << where.c_str();
    EXPECT_EQ(0, memcmp(bytes.toByteArray(), lump.getData(), lump.getLength())) << where.c_str();
}

void DoomMapPersistenceTest::blockMapExport(PersistenceElement &out, const DoomLineBlockGrid &blockMap)
{
    DoomMapPersistence::exportBlockMap(out, blockMap);
}

DoomMapPersistenceTest::TestLump DoomMapPersistenceTest::withCleanNames(const TestLump &lump, int recordSize,
                                                                          const int *nameOffsets, int nameCount)
{
    java::ArrayList<unsigned char> bytes = lump.getBytes();
    for (int record = 0; record + recordSize <= lump.getLength(); record += recordSize)
    {
        for (int n = 0; n < nameCount; n++)
        {
            bool ended = false;
            for (int k = 0; k < 8; k++)
            {
                unsigned char &c = bytes.get(record + nameOffsets[n] + k);
                ended = ended || c == 0;
                c = ended ? 0 : c;
            }
        }
    }
    return TestLump(lump.getName(), bytes);
}

int DoomMapPersistenceTest::expectMapsRoundTrip(const char *fileName)
{
    const java::ArrayList<TestLump> lumps = readWad(fileName);
    int maps = 0;
    for (int i = 0; i < lumps.size(); i++)
    {
        if (!isMap(lumps, i))
        {
            continue;
        }
        maps++;
        const java::String where = java::String(fileName) + " " + lumps.get(i).getName();
        expectRoundTrip(lumps.get(i + DoomMapPersistence::LINE_DEFS_LUMP), &DoomMapPersistence::importLineDefs,
                        &DoomMapPersistence::exportLineDefs, DoomMapPersistence::LINE_DEF_SIZE, where);
        const int sideDefNames[3] = { 4, 12, 20 };
        expectRoundTrip(withCleanNames(lumps.get(i + DoomMapPersistence::SIDE_DEFS_LUMP),
                                       DoomMapPersistence::SIDE_DEF_SIZE, sideDefNames, 3),
                        &DoomMapPersistence::importSideDefs,
                        &DoomMapPersistence::exportSideDefs, DoomMapPersistence::SIDE_DEF_SIZE, where);
        expectRoundTrip(lumps.get(i + DoomMapPersistence::VERTEXES_LUMP), &DoomMapPersistence::importVertices,
                        &DoomMapPersistence::exportVertices, DoomMapPersistence::VERTEX_SIZE, where);
        expectRoundTrip(lumps.get(i + DoomMapPersistence::SEGS_LUMP), &DoomMapPersistence::importSegs,
                        &DoomMapPersistence::exportSegs, DoomMapPersistence::SEG_SIZE, where);
        expectRoundTrip(lumps.get(i + DoomMapPersistence::SUB_SECTORS_LUMP), &DoomMapPersistence::importSubSectors,
                        &DoomMapPersistence::exportSubSectors, DoomMapPersistence::SUB_SECTOR_SIZE, where);
        expectRoundTrip(lumps.get(i + DoomMapPersistence::NODES_LUMP), &DoomMapPersistence::importNodes,
                        &DoomMapPersistence::exportNodes, DoomMapPersistence::NODE_SIZE, where);
        const int sectorNames[2] = { 4, 12 };
        expectRoundTrip(withCleanNames(lumps.get(i + DoomMapPersistence::SECTORS_LUMP),
                                       DoomMapPersistence::SECTOR_SIZE, sectorNames, 2),
                        &DoomMapPersistence::importSectors,
                        &DoomMapPersistence::exportSectors, DoomMapPersistence::SECTOR_SIZE, where);
        expectRoundTrip(lumps.get(i + DoomMapPersistence::BLOCK_MAP_LUMP), &DoomMapPersistence::importBlockMap,
                        &blockMapExport, 2, where);
        expectRejectRoundTrip(
            lumps.get(i + DoomMapPersistence::REJECT_LUMP),
            lumps.get(i + DoomMapPersistence::SECTORS_LUMP).getLength() / DoomMapPersistence::SECTOR_SIZE, where);
    }
    return maps;
}

FilePersistenceElement *DoomMapPersistenceTest::openWad(const char *fileName)
{
    const java::String path = DoomTestWads::pathOf(fileName);
    return FilePersistenceElement::open(path.c_str(), FilePersistenceElement::OPEN_READ);
}

TEST_F(DoomMapPersistenceTest, DoomMapsRoundTrip)
{
    const int maps = expectMapsRoundTrip("doom.wad");
    if (maps == 0)
    {
        GTEST_SKIP() << DoomTestWads::notFound("doom.wad").c_str();
    }
    EXPECT_EQ(maps, 36);
}

TEST_F(DoomMapPersistenceTest, SharewareMapsRoundTrip)
{
    const int maps = expectMapsRoundTrip("doomShareware.wad");
    if (maps == 0)
    {
        GTEST_SKIP() << DoomTestWads::notFound("doomShareware.wad").c_str();
    }
    EXPECT_EQ(maps, 36);
}

TEST_F(DoomMapPersistenceTest, ReadsAMapOfAWadFile)
{
    // Arrange
    const java::String path = DoomTestWads::pathOf("doom.wad");
    FilePersistenceElement *in = FilePersistenceElement::open(path.c_str(), FilePersistenceElement::OPEN_READ);
    if (in == nullptr)
    {
        GTEST_SKIP() << DoomTestWads::notFound("doom.wad").c_str();
    }
    const WadDirectory directory = WadArchivePersistence::importDirectory(*in);
    const int marker = directory.findLump("E1M1");

    // Action
    const java::ArrayList<int> maps = DoomMapPersistence::findMaps(directory);
    const DoomMap map = DoomMapPersistence::importMap(*in, directory, marker, DoomSkyBackground("F_SKY1", "SKY1"));
    in->close();
    delete in;

    // Assert
    ASSERT_EQ(36, maps.size());
    EXPECT_EQ(marker, maps.get(0));
    EXPECT_FALSE(DoomMapPersistence::isMapMarker(directory, marker + 1));
    EXPECT_TRUE(map.getName().equals("E1M1"));
    EXPECT_TRUE(map.getSkyBackground().getTexture().equals("SKY1"));
    EXPECT_EQ(directory.getLump(marker + DoomMapPersistence::VERTEXES_LUMP).getSize() / DoomMapPersistence::VERTEX_SIZE,
              map.getVertices().size());
    EXPECT_EQ(directory.getLump(marker + DoomMapPersistence::SECTORS_LUMP).getSize() / DoomMapPersistence::SECTOR_SIZE,
              map.getSectors().size());
    EXPECT_EQ(directory.getLump(marker + DoomMapPersistence::LINE_DEFS_LUMP).getSize() /
                  DoomMapPersistence::LINE_DEF_SIZE,
              map.getLines().size());
    EXPECT_EQ(directory.getLump(marker + DoomMapPersistence::NODES_LUMP).getSize() / DoomMapPersistence::NODE_SIZE,
              map.getNodes().size());
    EXPECT_EQ(directory.getLump(marker + DoomMapPersistence::REJECT_LUMP).getSize(),
              map.getSectorReachRejectionTable().getBytes().size());
}

TEST_F(DoomMapPersistenceTest, TheNodesOfEveryMapAreATreeWithTheLastNodeAsRoot)
{
    // Arrange
    FilePersistenceElement *in = openWad("doom.wad");
    if (in == nullptr)
    {
        GTEST_SKIP() << DoomTestWads::notFound("doom.wad").c_str();
    }
    const WadDirectory directory = WadArchivePersistence::importDirectory(*in);
    const java::ArrayList<int> maps = DoomMapPersistence::findMaps(directory);

    for (int m = 0; m < static_cast<int>(maps.size()); m++)
    {
        // Action
        const DoomMap map =
            DoomMapPersistence::importMap(*in, directory, maps.get(m), DoomSkyBackground("F_SKY1", "SKY1"));
        const DoomBspTree tree(map.getNodes());

        // Assert: the root is the last node, and every node hangs from it, named by one parent only
        EXPECT_EQ(tree.getRoot(), static_cast<int>(map.getNodes().size()) - 1) << map.getName().c_str();
        int namedChildren = 0;
        for (int i = 0; i < tree.getNumberOfNodes(); i++)
        {
            EXPECT_TRUE(tree.getDepth(i) >= 0) << map.getName().c_str() << " node " << i;
            for (int side = 0; side < 2; side++)
            {
                if (tree.getChildNode(i, side) != DoomBspTree::NO_NODE)
                {
                    namedChildren++;
                }
            }
        }
        EXPECT_EQ(namedChildren, tree.getNumberOfNodes() - 1) << map.getName().c_str();
    }
    in->close();
    delete in;
}

TEST_F(DoomMapPersistenceTest, AMapWhoseSegsReferToNoLineIsNotRead)
{
    // Arrange: a WAD with the lumps of E1M1 of doom.wad, whose first seg
    // refers to the line 0x7fff
    FilePersistenceElement *in = openWad("doom.wad");
    if (in == nullptr)
    {
        GTEST_SKIP() << DoomTestWads::notFound("doom.wad").c_str();
    }
    const WadDirectory original = WadArchivePersistence::importDirectory(*in);
    const int marker = original.findLump("E1M1");
    java::ArrayList<WadLump> lumps;
    java::ArrayList<java::ArrayList<unsigned char>> contents;
    int position = WadArchivePersistence::HEADER_SIZE;
    for (int i = 0; i <= DoomMapPersistence::BLOCK_MAP_LUMP; i++)
    {
        const WadLump &lump = original.getLump(marker + i);
        java::ArrayList<unsigned char> bytes = WadArchivePersistence::importLump(*in, lump);
        if (i == DoomMapPersistence::SEGS_LUMP)
        {
            // The line of a seg is its fourth short
            bytes.set(6, 0xff);
            bytes.set(7, 0x7f);
        }
        lumps.add(WadLump(lump.getName(), position, lump.getSize()));
        contents.add(bytes);
        position += lump.getSize();
    }
    in->close();
    delete in;
    const WadDirectory directory(java::String("PWAD"), lumps);
    java::ByteArrayOutputStream bytes;
    FilePersistenceElement out(&bytes);
    WadArchivePersistence::exportHeader(out, directory, position);
    for (int i = 0; i < contents.size(); i++)
    {
        if (contents.get(i).size() > 0)
        {
            out.writeBytes(&contents.get(i).get(0), 0, static_cast<int>(contents.get(i).size()));
        }
    }
    WadArchivePersistence::exportDirectory(out, directory);
    FilePersistenceElement *wad = FilePersistenceElement::ofBytes(bytes.toByteArray(), bytes.size());

    // Action
    java::String message;
    try
    {
        DoomMapPersistence::importMap(*wad, directory, 0, DoomSkyBackground("F_SKY1", "SKY1"));
    }
    catch (const java::IOException &e)
    {
        message = e.getMessage();
    }
    delete wad;

    // Assert
    EXPECT_STREQ("DoomMapPersistence: seg 0 refers to 32767 of 486", message.c_str());
}

TEST_F(DoomMapPersistenceTest, ReadsTheRecords)
{
    // Arrange: one vertex and one node, little endian
    const unsigned char vertex[] = { 0x40, 0x00, 0xe0, 0xff };
    const unsigned char node[] = { 0x10, 0x00, 0x20, 0x00, 0x00, 0x00, 0x40, 0x00, // partition
                                   0x40, 0x00, 0x00, 0x00, 0x10, 0x00, 0x30, 0x00, // right: top, bottom, left, right
                                   0x40, 0x00, 0x00, 0x00, 0xf0, 0xff, 0x10, 0x00, // left
                                   0x03, 0x00, 0x05, 0x80 };                       // children
    FilePersistenceElement *vertexIn = FilePersistenceElement::ofBytes(vertex, 4);
    FilePersistenceElement *nodeIn = FilePersistenceElement::ofBytes(node, 28);

    // Action
    const java::ArrayList<Vector2Di> vertices = DoomMapPersistence::importVertices(*vertexIn, 4);
    const java::ArrayList<DoomBspNode> nodes = DoomMapPersistence::importNodes(*nodeIn, 28);
    delete vertexIn;
    delete nodeIn;

    // Assert
    ASSERT_EQ(vertices.size(), 1);
    EXPECT_EQ(vertices.get(0), Vector2Di(64, -32));
    ASSERT_EQ(nodes.size(), 1);
    EXPECT_EQ(nodes.get(0).getPartitionOrigin(), Vector2Di(16, 32));
    EXPECT_EQ(nodes.get(0).getPartitionDirection(), Vector2Di(0, 64));
    EXPECT_EQ(nodes.get(0).getRightBounds(), Bounds2Di(Vector2Di(16, 0), Vector2Di(48, 64)));
    EXPECT_EQ(nodes.get(0).getLeftBounds(), Bounds2Di(Vector2Di(-16, 0), Vector2Di(16, 64)));
    EXPECT_EQ(nodes.get(0).getRightChild(), 3);
    EXPECT_TRUE(DoomBspNode::isLeaf(nodes.get(0).getLeftChild()));
    EXPECT_EQ(DoomBspNode::indexOf(nodes.get(0).getLeftChild()), 5);
}

TEST_F(DoomMapPersistenceTest, ReadsAndWritesTheThingsOfAMap)
{
    // Arrange
    FilePersistenceElement *in = openWad("doom.wad");
    if (in == nullptr)
    {
        GTEST_SKIP() << DoomTestWads::notFound("doom.wad").c_str();
    }
    const WadDirectory directory = WadArchivePersistence::importDirectory(*in);
    const int marker = directory.findLump("E1M1");
    const WadLump &lump = directory.getLump(marker + DoomMapPersistence::THINGS_LUMP);
    const java::ArrayList<unsigned char> original = WadArchivePersistence::importLump(*in, lump);

    // Action
    const java::ArrayList<DoomMapThing> things = DoomMapPersistence::importMapThings(*in, directory, marker);
    in->close();
    delete in;
    java::ByteArrayOutputStream bytes;
    FilePersistenceElement out(&bytes);
    DoomMapPersistence::exportThings(out, things);

    // Assert: the first player starts at (1056, -3616), facing +y
    ASSERT_EQ(lump.getSize() / DoomMapPersistence::THING_SIZE, things.size());
    int starts = 0;
    for (int i = 0; i < things.size(); i++)
    {
        if (things.get(i).getThingType() == DoomMapThingType::PLAYER_1_START)
        {
            starts++;
            EXPECT_EQ(1056, things.get(i).getPosition().x());
            EXPECT_EQ(-3616, things.get(i).getPosition().y());
            EXPECT_EQ(90, things.get(i).getAngle());
        }
    }
    EXPECT_EQ(1, starts);
    ASSERT_EQ(original.size(), static_cast<long>(bytes.size()));
    EXPECT_EQ(0, memcmp(&original.get(0), bytes.toByteArray(), original.size()));
}

namespace {

java::ArrayList<unsigned char> wordBytes(const short *words, int wordCount, int extraBytes)
{
    java::ArrayList<unsigned char> data;
    for (int i = 0; i < wordCount; i++)
    {
        data.add(static_cast<unsigned char>(words[i] & 0xFF));
        data.add(static_cast<unsigned char>((words[i] >> 8) & 0xFF));
    }
    for (int i = 0; i < extraBytes; i++)
    {
        data.add(0);
    }
    return data;
}

}

TEST_F(DoomMapPersistenceTest, given_blockMapLump_when_imported_then_itsHeaderOffsetsAndListsAreItsWords)
{
    // Arrange: 2 x 1 blocks, two lists, the last one without its end, and an odd byte
    const short words[] = { -776, -4872, 2, 1, 6, 10, 0, 0, 1, -1, 0, 1 };
    const int wordCount = 12;
    const java::ArrayList<unsigned char> data = wordBytes(words, wordCount, 1);
    FilePersistenceElement *in = FilePersistenceElement::ofBytes(&data.get(0), static_cast<int>(data.size()));

    // Action
    const DoomLineBlockGrid grid = DoomMapPersistence::importBlockMap(*in, static_cast<int>(data.size()));
    delete in;

    // Assert
    ASSERT_EQ(grid.getWords().size(), wordCount);
    for (int i = 0; i < wordCount; i++)
    {
        EXPECT_EQ(static_cast<int>(grid.getWords().get(i)), static_cast<int>(words[i]));
    }
    EXPECT_EQ(grid.getOrigin(), Vector2Di(-776, -4872));
    EXPECT_EQ(grid.getListStarts().size(), 2);
}

TEST_F(DoomMapPersistenceTest, given_lumpShorterThanAHeader_when_imported_then_itsWordsAreKept)
{
    // Arrange
    const short words[] = { 5, -1, 7 };
    const java::ArrayList<unsigned char> data = wordBytes(words, 3, 0);
    FilePersistenceElement *in = FilePersistenceElement::ofBytes(&data.get(0), static_cast<int>(data.size()));

    // Action
    const DoomLineBlockGrid grid = DoomMapPersistence::importBlockMap(*in, static_cast<int>(data.size()));
    delete in;

    // Assert
    EXPECT_FALSE(grid.hasHeader());
    EXPECT_EQ(grid.getWords().size(), 3);
    EXPECT_EQ(static_cast<int>(grid.getWords().get(1)), -1);
}
