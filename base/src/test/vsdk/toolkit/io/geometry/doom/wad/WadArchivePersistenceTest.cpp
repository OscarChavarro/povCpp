#include <gtest/gtest.h>
#include <cstring>

#include "java/io/ByteArrayOutputStream.h"
#include "java/io/IOException.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/geometry/doom/wad/WadArchivePersistence.h"
#include "vsdk/toolkit/io/geometry/doom/wad/DoomTestWads.h"

/**
The tests of WadArchivePersistence, with their helpers.
*/
class WadArchivePersistenceTest : public ::testing::Test
{
  protected:
    /**
    A WAD of two lumps: the header, the bytes of the lumps and the directory
    */
    static java::ByteArrayOutputStream *writeSmallWad();

    /**
    The header and the directory of a WAD file of the tests, written as they were
    */
    static void expectTheDirectoryWrittenAsItWas(const char *fileName);
};

java::ByteArrayOutputStream *WadArchivePersistenceTest::writeSmallWad()
{
    java::ArrayList<WadLump> lumps;
    lumps.add(WadLump("FIRST", WadArchivePersistence::HEADER_SIZE, 3));
    lumps.add(WadLump("SECOND", WadArchivePersistence::HEADER_SIZE + 3, 0));
    const WadDirectory directory("PWAD", lumps);
    const unsigned char data[] = { 7, 8, 9 };
    java::ByteArrayOutputStream *bytes = new java::ByteArrayOutputStream();
    FilePersistenceElement out(bytes);
    WadArchivePersistence::exportHeader(out, directory, WadArchivePersistence::HEADER_SIZE + 3);
    out.writeBytes(data, 0, 3);
    WadArchivePersistence::exportDirectory(out, directory);
    return bytes;
}

TEST_F(WadArchivePersistenceTest, ReadsWhatItWrites)
{
    // Arrange
    java::ByteArrayOutputStream *bytes = writeSmallWad();
    FilePersistenceElement *in = FilePersistenceElement::ofBytes(bytes->toByteArray(), bytes->size());

    // Action
    const WadDirectory directory = WadArchivePersistence::importDirectory(*in);
    const java::ArrayList<unsigned char> first = WadArchivePersistence::importLump(*in, directory.getLump(0));
    const java::ArrayList<unsigned char> second = WadArchivePersistence::importLump(*in, directory.getLump(1));
    delete in;

    // Assert
    EXPECT_EQ(WadArchivePersistence::HEADER_SIZE + 3 + 2 * WadArchivePersistence::ENTRY_SIZE, bytes->size());
    EXPECT_TRUE(directory.getIdentification().equals("PWAD"));
    ASSERT_EQ(2, directory.getLumpCount());
    EXPECT_TRUE(directory.getLump(1).getName().equals("SECOND"));
    EXPECT_EQ(1, directory.findLump("second"));
    EXPECT_EQ(-1, directory.findLump("THIRD"));
    ASSERT_EQ(3, first.size());
    EXPECT_EQ(9, first.get(2));
    EXPECT_EQ(0, second.size());
    delete bytes;
}

TEST_F(WadArchivePersistenceTest, AShortFileIsNotAWad)
{
    const unsigned char bytes[] = { 'I', 'W', 'A', 'D', 1, 0 };
    FilePersistenceElement *in = FilePersistenceElement::ofBytes(bytes, 6);
    EXPECT_THROW(WadArchivePersistence::importDirectory(*in), java::IOException);
    delete in;
}

void WadArchivePersistenceTest::expectTheDirectoryWrittenAsItWas(const char *fileName)
{
    // Arrange
    const java::String path = DoomTestWads::pathOf(fileName);
    FilePersistenceElement *in = FilePersistenceElement::open(path.c_str(), FilePersistenceElement::OPEN_READ);
    if (in == nullptr)
    {
        GTEST_SKIP() << DoomTestWads::notFound(fileName).c_str();
    }
    const WadDirectory directory = WadArchivePersistence::importDirectory(*in);
    const java::ArrayList<unsigned char> header =
        WadArchivePersistence::importLump(*in, WadLump("", 0, WadArchivePersistence::HEADER_SIZE));
    const int directoryPosition =
        header.get(8) | (header.get(9) << 8) | (header.get(10) << 16) | (header.get(11) << 24);
    const java::ArrayList<unsigned char> entries = WadArchivePersistence::importLump(
        *in, WadLump("", directoryPosition, directory.getLumpCount() * WadArchivePersistence::ENTRY_SIZE));
    in->close();
    delete in;

    // Action
    java::ByteArrayOutputStream bytes;
    FilePersistenceElement out(&bytes);
    WadArchivePersistence::exportHeader(out, directory, directoryPosition);
    WadArchivePersistence::exportDirectory(out, directory);

    // Assert
    EXPECT_TRUE(directory.getIdentification().equals("IWAD"));
    EXPECT_GE(directory.findLump("E1M1"), 0);
    ASSERT_EQ(header.size() + entries.size(), bytes.size());
    EXPECT_EQ(0, memcmp(bytes.toByteArray(), &header.get(0), header.size()));
    EXPECT_EQ(0, memcmp(bytes.toByteArray() + header.size(), &entries.get(0), entries.size()));
}
TEST_F(WadArchivePersistenceTest, WritesTheDirectoryOfDoomAsItWas)
{
    expectTheDirectoryWrittenAsItWas("doom.wad");
}

TEST_F(WadArchivePersistenceTest, WritesTheDirectoryOfTheSharewareWadAsItWas)
{
    expectTheDirectoryWrittenAsItWas("doomShareware.wad");
}
