#include <gtest/gtest.h>

#include "vsdk/toolkit/environment/geometry/doom/DoomLine.h"

/*
C++ counterpart of Java's `DoomLineTest`.
*/
TEST(DoomLineTest, given_flags_when_asked_then_theBitsOfTheRecord)
{
    // Arrange: a secret door of two sides
    const DoomLine line(3, 4, 0x24, 1, 0, 0, 1);

    // Action / Assert
    EXPECT_TRUE(line.hasFlag(DoomLineFlag::TWO_SIDED));
    EXPECT_TRUE(line.hasFlag(DoomLineFlag::SECRET));
    EXPECT_FALSE(line.hasFlag(DoomLineFlag::BLOCKS));
    EXPECT_EQ(line.getFlags(),
        DoomLineFlagUtil::getMask(DoomLineFlag::TWO_SIDED) | DoomLineFlagUtil::getMask(DoomLineFlag::SECRET));
}

TEST(DoomLineTest, given_flag_when_asked_then_itsBit)
{
    // Action / Assert
    EXPECT_EQ(DoomLineFlagUtil::getMask(DoomLineFlag::BLOCKS), 1);
    EXPECT_EQ(DoomLineFlagUtil::getMask(DoomLineFlag::BLOCKS_MONSTERS), 2);
    EXPECT_EQ(DoomLineFlagUtil::getMask(DoomLineFlag::TWO_SIDED), 4);
    EXPECT_EQ(DoomLineFlagUtil::getMask(DoomLineFlag::UPPER_TEXTURE_UNPEGGED), 8);
    EXPECT_EQ(DoomLineFlagUtil::getMask(DoomLineFlag::LOWER_TEXTURE_UNPEGGED), 16);
    EXPECT_EQ(DoomLineFlagUtil::getMask(DoomLineFlag::SECRET), 32);
}

TEST(DoomLineTest, given_lineOfOneSide_when_asked_then_onlyTheFrontOne)
{
    // Arrange
    const DoomLine line(0, 1, 1, 0, 0, 7, DoomLineSideIndexUtil::getIndex(DoomLineSideIndex::NO_SIDE));

    // Action / Assert
    EXPECT_TRUE(line.hasFrontSide());
    EXPECT_TRUE(line.hasSide(0));
    EXPECT_FALSE(line.hasBackSide());
    EXPECT_FALSE(line.hasSide(1));
    EXPECT_EQ(line.getBackSide(), -1);
    EXPECT_FALSE(DoomLine().hasFrontSide());
}
