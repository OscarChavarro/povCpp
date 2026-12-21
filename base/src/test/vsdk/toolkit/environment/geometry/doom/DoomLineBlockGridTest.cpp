#include <gtest/gtest.h>
#include <initializer_list>

#include "vsdk/toolkit/environment/geometry/doom/DoomLineBlockGrid.h"

TEST(DoomLineBlockGridTest, HeaderAndLists)
{
    // Arrange: 2 x 1 blocks at (-64, 32); both blocks share the list at word 6
    java::ArrayList<short> words;
    const short lump[] = { -64, 32, 2, 1, 6, 6, 0, 12, 13, -1 };
    for (int i = 0; i < 10; i++)
    {
        words.add(lump[i]);
    }
    const DoomLineBlockGrid blockMap(words);

    // Assert
    EXPECT_TRUE(blockMap.hasHeader());
    EXPECT_EQ(blockMap.getOrigin(), Vector2Di(-64, 32));
    EXPECT_EQ(blockMap.getColumns(), 2);
    EXPECT_EQ(blockMap.getRows(), 1);
    EXPECT_EQ(blockMap.getListOffset(0, 0), 6);
    EXPECT_EQ(blockMap.getListOffset(1, 0), 6);
    EXPECT_EQ(blockMap.getWords().get(7), 12);
    EXPECT_EQ(blockMap.getWords().get(9), DoomLineBlockGrid::LIST_END);
}

TEST(DoomLineBlockGridTest, EmptyLumpHasNoHeader)
{
    // Assert
    EXPECT_FALSE(DoomLineBlockGrid().hasHeader());
    EXPECT_EQ(DoomLineBlockGrid().getBlockCount(), 0);
    EXPECT_EQ(DoomLineBlockGrid().getListStarts().size(), 0);
}

namespace {

DoomLineBlockGrid gridOf(const short *lump, int length)
{
    java::ArrayList<short> words;
    for ( int i = 0; i < length; i++ ) {
        words.add(lump[i]);
    }
    return DoomLineBlockGrid(words);
}

/**
2 x 1 blocks at (0, 0): the list of the block 0 at word 6 (its head, the
lines 0 and 1) and the one of the block 1 at word 10 (its head and the line 1)
*/
DoomLineBlockGrid twoBlocks()
{
    const short lump[] = { 0, 0, 2, 1, 6, 10, 0, 0, 1, -1, 0, 1, -1 };
    return gridOf(lump, 13);
}

java::ArrayList<int> integers(std::initializer_list<int> values)
{
    java::ArrayList<int> list;
    for ( int value : values ) {
        list.add(value);
    }
    return list;
}

}

TEST(DoomLineBlockGridTest, given_twoBlocks_when_blocksAsked_then_theirPlacesAndBoxesAreTheGrid)
{
    // Arrange
    const DoomLineBlockGrid grid = twoBlocks();

    // Assert
    EXPECT_EQ(grid.getBlockCount(), 2);
    EXPECT_EQ(grid.getColumnOf(1), 1);
    EXPECT_EQ(grid.getRowOf(1), 0);
    EXPECT_EQ(grid.getListOffsetOf(1), 10);
    EXPECT_EQ(grid.getBlockBounds(1).getMinimum(), Vector2Di(128, 0));
    EXPECT_EQ(grid.getBlockBounds(1).getMaximum(), Vector2Di(256, 128));
    EXPECT_EQ(grid.getBounds().getMinimum(), Vector2Di(0, 0));
    EXPECT_EQ(grid.getBounds().getMaximum(), Vector2Di(256, 128));
}

TEST(DoomLineBlockGridTest, given_twoBlocks_when_listsAsked_then_eachOneEndsAtItsEnd)
{
    // Arrange
    const DoomLineBlockGrid grid = twoBlocks();

    // Assert
    EXPECT_TRUE(grid.getListStarts().equals(integers({ 6, 10 })));
    EXPECT_TRUE(grid.getListWords(6).equals(integers({ 0, 0, 1 })));
    EXPECT_TRUE(grid.getLines(0).equals(integers({ 0, 1 })));
    EXPECT_TRUE(grid.getLines(1).equals(integers({ 1 })));
    EXPECT_TRUE(grid.getBlocksOfList(0).equals(integers({ 0 })));
    EXPECT_TRUE(grid.getBlocksOfList(1).equals(integers({ 1 })));
    EXPECT_TRUE(grid.getBlocksOfList(2).equals(integers({})));
    EXPECT_TRUE(grid.getLinesOf(integers({ 0, 1 })).equals(integers({ 0, 1 })));
}

TEST(DoomLineBlockGridTest, given_twoBlocks_when_listOfAWordAsked_then_itIsTheListThatHoldsIt)
{
    // Arrange
    const DoomLineBlockGrid grid = twoBlocks();

    // Assert
    EXPECT_EQ(grid.getListIndexOf(6), 0);
    EXPECT_EQ(grid.getListIndexOf(9), 0);
    EXPECT_EQ(grid.getListIndexOf(11), 1);
    EXPECT_EQ(grid.getListIndexOf(5), -1);
    EXPECT_EQ(grid.getListIndexOf(13), -1);
}

TEST(DoomLineBlockGridTest, given_sharedList_when_blocksOfItAsked_then_bothPointToIt)
{
    // Arrange
    const short lump[] = { -64, 32, 2, 1, 6, 6, 0, 12, 13, -1 };
    const DoomLineBlockGrid grid = gridOf(lump, 10);

    // Assert
    EXPECT_TRUE(grid.getBlocksOfList(0).equals(integers({ 0, 1 })));
    EXPECT_TRUE(grid.getLines(1).equals(integers({ 12, 13 })));
}

TEST(DoomLineBlockGridTest, given_truncatedLumps_when_read_then_onlyWhatTheyHoldIsUsed)
{
    // Arrange: 2 x 2 blocks with one offset; one list without its end
    const short oneOffsetLump[] = { 0, 0, 2, 2, 5 };
    const short noEndLump[] = { 0, 0, 1, 1, 5, 0, 3 };
    const DoomLineBlockGrid oneOffset = gridOf(oneOffsetLump, 5);
    const DoomLineBlockGrid noEnd = gridOf(noEndLump, 7);

    // Assert
    EXPECT_EQ(oneOffset.getBlockCount(), 1);
    EXPECT_EQ(oneOffset.getListStarts().size(), 0);
    EXPECT_TRUE(noEnd.getListStarts().equals(integers({ 5 })));
    EXPECT_TRUE(noEnd.getLines(0).equals(integers({ 3 })));
}
