#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapVertexColumn.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapTestRooms.h"

/*
C++ counterpart of Java's `DoomMapVertexColumnTest`: the columns of 3D
vertices of the two rooms of DoomMapTest: the left one goes from 0 to 128 and
the right one from -16 to 96.
*/
TEST(DoomMapVertexColumnTest, given_vertexBetweenTwoSectors_when_columnsMade_then_heightsOfBothInOrder)
{
    // Arrange
    const DoomMap map = twoRooms();

    // Action
    const java::ArrayList<DoomMapVertexColumn> columns = DoomMapVertexColumn::columnsOf(map);

    // Assert
    ASSERT_EQ(columns.size(), 6);
    const DoomMapVertexColumn& column = columns.get(4);
    EXPECT_EQ(column.getIndex(), 4);
    EXPECT_EQ(column.getPosition(), Vector2Di(64, 128));
    ASSERT_EQ(column.getHeightCount(), 4);
    EXPECT_EQ(column.getLowest(), -16);
    EXPECT_EQ(column.getHeight(1), 0);
    EXPECT_EQ(column.getHeight(2), 96);
    EXPECT_EQ(column.getHighest(), 128);
}

TEST(DoomMapVertexColumnTest, given_vertexWithoutSegments_when_columnsMade_then_heightsOfItsSector)
{
    // Arrange
    const DoomMap map = twoRooms();

    // Action
    const DoomMapVertexColumn column = DoomMapVertexColumn::columnsOf(map).get(3);

    // Assert
    EXPECT_EQ(column.getHeightCount(), 2);
    EXPECT_EQ(column.getLowest(), -16);
    EXPECT_EQ(column.getHighest(), 96);
}

TEST(DoomMapVertexColumnTest, given_repeatedHeights_when_made_then_eachHeightOnce)
{
    // Arrange
    java::ArrayList<int> heights;
    heights.add(72);
    heights.add(-8);
    heights.add(72);

    // Action
    const DoomMapVertexColumn column(0, Vector2Di(1, 2), heights);

    // Assert
    EXPECT_EQ(column.getHeightCount(), 2);
    EXPECT_EQ(column.getLowest(), -8);
    EXPECT_EQ(column.getHighest(), 72);
}
