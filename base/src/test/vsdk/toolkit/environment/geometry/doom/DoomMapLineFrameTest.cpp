#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapLineFrame.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapTestRooms.h"

/*
C++ counterpart of Java's `DoomMapLineFrameTest`: the frame of the line
between the two rooms of DoomMapTest: the left one goes from 0 to 128 and the
right one from -16 to 96.
*/
TEST(DoomMapLineFrameTest, given_lineBetweenTwoSectors_when_framesMade_then_heightsOfBothInOrder)
{
    // Action
    const java::ArrayList<DoomMapLineFrame> frames = DoomMapLineFrame::framesOf(twoRooms());

    // Assert
    ASSERT_EQ(frames.size(), 1);
    const DoomMapLineFrame& frame = frames.get(0);
    EXPECT_EQ(frame.getIndex(), 0);
    EXPECT_EQ(frame.getStart().getIndex(), 1);
    EXPECT_EQ(frame.getStart().getPosition(), Vector2Di(64, 0));
    EXPECT_EQ(frame.getEnd().getIndex(), 4);
    EXPECT_EQ(frame.getEnd().getPosition(), Vector2Di(64, 128));
    ASSERT_EQ(frame.getHeightCount(), 4);
    EXPECT_EQ(frame.getHeight(0), -16);
    EXPECT_EQ(frame.getHeight(1), 0);
    EXPECT_EQ(frame.getHeight(2), 96);
    EXPECT_EQ(frame.getHeight(3), 128);
}

TEST(DoomMapLineFrameTest, given_lineWithoutSides_when_framesMade_then_atTheHeightZero)
{
    // Arrange
    const DoomMap rooms = twoRooms();
    const int noSide = DoomLineSideIndexUtil::getIndex(DoomLineSideIndex::NO_SIDE);
    java::ArrayList<DoomLine> lines = rooms.getLines();
    lines.add(DoomLine(0, 5, 0, 0, 0, noSide, noSide));
    const DoomMap map(rooms.getName(), rooms.getSkyBackground(), rooms.getVertices(), rooms.getSectors(),
                      rooms.getLineSides(), lines, rooms.getLineSegments(), rooms.getLeaves(), rooms.getNodes(),
                      rooms.getLineBlockGrid(), rooms.getSectorReachRejectionTable());

    // Action
    const DoomMapLineFrame frame = DoomMapLineFrame::framesOf(map).get(1);

    // Assert
    EXPECT_EQ(frame.getHeightCount(), 1);
    EXPECT_EQ(frame.getHeight(0), 0);
}
