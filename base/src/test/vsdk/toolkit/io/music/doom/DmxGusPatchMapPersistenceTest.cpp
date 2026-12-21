#include <gtest/gtest.h>

#include <cstring>

#include "java/io/IOException.h"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/music/doom/DmxGusPatchMapPersistence.h"
#include "vsdk/toolkit/media/music/synthesis/SampledInstrumentMap.h"

/**
The tests of DmxGusPatchMapPersistence, with their helpers.
*/
class DmxGusPatchMapPersistenceTest : public ::testing::Test
{
  protected:
    static SampledInstrumentMap *read(const char *text, int length, int memory);
};

SampledInstrumentMap *DmxGusPatchMapPersistenceTest::read(const char *text, int length, int memory)
{
    FilePersistenceElement *in =
        FilePersistenceElement::ofBytes(reinterpret_cast<const unsigned char *>(text), length);
    SampledInstrumentMap *map = nullptr;
    try
    {
        map = DmxGusPatchMapPersistence::importPatchMap(*in, length, memory);
    }
    catch (const java::IOException &)
    {
        map = nullptr;
    }
    delete in;
    return map;
}

TEST_F(DmxGusPatchMapPersistenceTest, ReadsTheLinesOfThePatches)
{
    // Arrange: comments, an empty line, a line with too few fields, spaces and the line ends of DOS
    const char *text = "# The patches\r\n"
                       "\r\n"
                       "0, 2, 1, 0, 0, acpiano # a comment\r\n"
                       "1,2,3\r\n"
                       "2, 2, 1, 2, 2, eguitar\r\n"
                       " 163 , 128, 129, 130, 163 , bdrum1\r\n"
                       "155, 128, 128, 128, 128, highq\r\n"
                       "128, 128, 128, 128, 128, blank";
    const int length = static_cast<int>(strlen(text));

    // Action
    SampledInstrumentMap *small = read(text, length, 256);
    SampledInstrumentMap *large = read(text, length, 1024);
    SampledInstrumentMap *unlimited = read(text, length, DmxGusPatchMapPersistence::UNLIMITED_MEMORY);

    // Assert: the file of a patch is the one of the first line that has it
    ASSERT_NE(nullptr, small);
    ASSERT_NE(nullptr, large);
    ASSERT_NE(nullptr, unlimited);
    EXPECT_STREQ("eguitar", unlimited->getProgramFile(2).c_str());
    EXPECT_STREQ("bdrum1", unlimited->getPercussionFile(35).c_str());
    EXPECT_STREQ("highq", unlimited->getPercussionFile(27).c_str());
    EXPECT_STREQ("", unlimited->getPercussionFile(0).c_str());
    EXPECT_STREQ("acpiano", small->getProgramFile(0).c_str());
    EXPECT_STREQ("", small->getProgramFile(1).c_str());
    EXPECT_STREQ("acpiano", small->getProgramFile(2).c_str());
    EXPECT_STREQ("eguitar", large->getProgramFile(2).c_str());
    EXPECT_STREQ("bdrum1", large->getPercussionFile(35).c_str());
    EXPECT_STREQ("", large->getPercussionFile(36).c_str());
    delete small;
    delete unlimited;
    delete large;
}

TEST_F(DmxGusPatchMapPersistenceTest, TheTextEndsAtItsFirstNullCharacter)
{
    // Arrange: a line, a null character and another line
    const char text[] = "0, 2, 1, 0, 0, acpiano\n\0" "1, 2, 1, 0, 0, brpiano\n";

    // Action
    SampledInstrumentMap *map = read(text, static_cast<int>(sizeof(text)) - 1, 1024);

    // Assert
    ASSERT_NE(nullptr, map);
    EXPECT_STREQ("acpiano", map->getProgramFile(0).c_str());
    EXPECT_STREQ("", map->getProgramFile(1).c_str());
    delete map;
}

TEST_F(DmxGusPatchMapPersistenceTest, ALineWithAWrongNumberIsNotRead)
{
    // Arrange
    const char *text = "0, 2, x, 0, 0, acpiano\n";

    // Action
    SampledInstrumentMap *map = read(text, static_cast<int>(strlen(text)), 1024);

    // Assert
    EXPECT_EQ(nullptr, map);
}
