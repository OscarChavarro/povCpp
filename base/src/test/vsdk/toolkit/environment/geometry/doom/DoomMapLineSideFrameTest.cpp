#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/doom/DoomBspLeafTestFixtures.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapLineSideFrame.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapTestRooms.h"

/*
C++ counterpart of Java's `DoomMapLineSideFrameTest`: the two edges of the
line between the two rooms of DoomMapTest: it goes up from the vertex 1 to the
vertex 4, with the right room (sector 1) in front and the left one (sector 0)
behind.
*/
TEST(DoomMapLineSideFrameTest, given_lineBetweenTwoSectors_when_framesMade_then_twoOppositeEdgesWithTheHeightsOfTheirSectors)
{
    // Action
    const java::ArrayList<DoomMapLineSideFrame> frames = DoomMapLineSideFrame::framesOf(twoRooms());

    // Assert
    ASSERT_EQ(frames.size(), 2);
    const DoomMapLineSideFrame& front = frames.get(0);
    const DoomMapLineSideFrame& back = frames.get(1);
    EXPECT_EQ(front.getLineSide(), 0);
    EXPECT_EQ(front.getSector(), 1);
    EXPECT_EQ(front.getFrame().getIndex(), 0);
    EXPECT_EQ(front.getFrame().getStart().getIndex(), 1);
    EXPECT_EQ(front.getFrame().getEnd().getIndex(), 4);
    ASSERT_EQ(front.getFrame().getHeightCount(), 2);
    EXPECT_EQ(front.getFrame().getHeight(0), -16);
    EXPECT_EQ(front.getFrame().getHeight(1), 96);
    EXPECT_EQ(back.getLineSide(), 1);
    EXPECT_EQ(back.getSector(), 0);
    EXPECT_EQ(back.getFrame().getIndex(), 0);
    EXPECT_EQ(back.getFrame().getStart().getIndex(), 4);
    EXPECT_EQ(back.getFrame().getEnd().getIndex(), 1);
    ASSERT_EQ(back.getFrame().getHeightCount(), 2);
    EXPECT_EQ(back.getFrame().getHeight(0), 0);
    EXPECT_EQ(back.getFrame().getHeight(1), 128);
}

TEST(DoomMapLineSideFrameTest, given_lineSegments_when_framesMade_then_edgesBetweenTheirVerticesWithTheSideAndTheSectorOfTheirLine)
{
    // Arrange
    const DoomMap split = DoomBspLeafTestFixtures::splitLines();

    // Action
    const java::ArrayList<DoomMapLineSideFrame> frames = DoomMapLineSideFrame::framesOfLineSegments(split);
    const DoomMapLineSideFrame back = DoomMapLineSideFrame::ofLineSegment(twoRooms(), 1);

    // Assert: the seg 0 is the right half of the line 0; the seg 1 of the two rooms runs along the back side
    ASSERT_EQ(frames.size(), 6);
    EXPECT_EQ(frames.get(0).getLineSide(), 0);
    EXPECT_EQ(frames.get(0).getSector(), 0);
    EXPECT_EQ(frames.get(0).getFrame().getIndex(), 0);
    EXPECT_EQ(frames.get(0).getFrame().getStart().getIndex(), 4);
    EXPECT_EQ(frames.get(0).getFrame().getEnd().getIndex(), 3);
    EXPECT_EQ(frames.get(0).getFrame().getHeight(0), 0);
    EXPECT_EQ(frames.get(0).getFrame().getHeight(1), 128);
    EXPECT_EQ(frames.get(3).getFrame().getIndex(), 2);
    EXPECT_EQ(back.getLineSide(), 1);
    EXPECT_EQ(back.getSector(), 0);
    EXPECT_EQ(back.getFrame().getStart().getIndex(), 4);
    EXPECT_EQ(back.getFrame().getEnd().getIndex(), 1);
}

TEST(DoomMapLineSideFrameTest, given_sideSharedByTwoLinesAndLineWithoutSides_when_framesMade_then_anEdgeInEachLineThatHasIt)
{
    // Arrange
    const DoomMap rooms = twoRooms();
    const int none = DoomLineSideIndexUtil::getIndex(DoomLineSideIndex::NO_SIDE);
    java::ArrayList<DoomLine> lines = rooms.getLines();
    lines.add(DoomLine(0, 5, 0, 0, 0, none, none));
    lines.add(DoomLine(5, 4, 0, 0, 0, 1, none));
    const DoomMap map(rooms.getName(), rooms.getSkyBackground(), rooms.getVertices(), rooms.getSectors(),
                      rooms.getLineSides(), lines, rooms.getLineSegments(), rooms.getLeaves(), rooms.getNodes(),
                      rooms.getLineBlockGrid(), rooms.getSectorReachRejectionTable());

    // Action
    const java::ArrayList<DoomMapLineSideFrame> frames = DoomMapLineSideFrame::framesOf(map);

    // Assert
    ASSERT_EQ(frames.size(), 3);
    EXPECT_EQ(frames.get(2).getLineSide(), 1);
    EXPECT_EQ(frames.get(2).getFrame().getIndex(), 2);
    EXPECT_EQ(frames.get(2).getFrame().getStart().getIndex(), 5);
}
