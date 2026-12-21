#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapTestRooms.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomSectorReachPair.h"

/*
C++ counterpart of Java's `DoomSectorReachPairTest`: the cells of the REJECT
matrix of the two rooms of DoomMapTest: the sector 0 is the left room (from
x = 0 to 64, floor 0, ceiling 128) and the sector 1 the right room (from
x = 64 to 128, floor -16, ceiling 96).
*/
namespace {

const double EPS = 1.0e-9;

/**
The two rooms with another REJECT lump
*/
DoomMap twoRoomsWithReject(const java::ArrayList<unsigned char>& bytes)
{
    const DoomMap rooms = twoRooms();
    return DoomMap(rooms.getName(), rooms.getSkyBackground(), rooms.getVertices(), rooms.getSectors(),
                   rooms.getLineSides(), rooms.getLines(), rooms.getLineSegments(), rooms.getLeaves(), rooms.getNodes(),
                   rooms.getLineBlockGrid(), DoomSectorReachRejectionTable(2, bytes));
}

}

TEST(DoomSectorReachPairTest, given_twoRooms_when_pairMade_then_itsCentersAreThoseOfTheAreasOfTheRooms)
{
    // Arrange
    const DoomMap map = twoRooms();

    // Action
    const DoomSectorReachPair pair(map, 0, 1);

    // Assert
    EXPECT_EQ(pair.getFrom(), 0);
    EXPECT_EQ(pair.getTo(), 1);
    EXPECT_NEAR(pair.getFromCenter().x, 32.0, EPS);
    EXPECT_NEAR(pair.getFromCenter().y, 64.0, EPS);
    EXPECT_NEAR(pair.getToCenter().x, 96.0, EPS);
    EXPECT_NEAR(pair.getToCenter().y, 64.0, EPS);
}

TEST(DoomSectorReachPairTest, given_twoRooms_when_sightLineMade_then_itGoesFromTheMiddleOfOneRoomToTheOther)
{
    // Arrange
    const DoomSectorReachPair pair(twoRooms(), 0, 1);

    // Action
    const DoomMapLineFrame line = pair.getSightLine();

    // Assert: each end has the number of its sector and the middle height of its room
    EXPECT_EQ(line.getHeightCount(), 1);
    EXPECT_EQ(line.getStart().getIndex(), 0);
    EXPECT_EQ(line.getStart().getPosition().x(), 32);
    EXPECT_EQ(line.getStart().getHeight(0), 64);
    EXPECT_EQ(line.getEnd().getIndex(), 1);
    EXPECT_EQ(line.getEnd().getPosition().x(), 96);
    EXPECT_EQ(line.getEnd().getHeight(0), 40);
}

TEST(DoomSectorReachPairTest, given_oneBitSet_when_pairsMade_then_onlyThatDirectionIsRejected)
{
    // Arrange: the bit 1 is the pair (0, 1), the bit 2 the pair (1, 0)
    java::ArrayList<unsigned char> bytes;
    bytes.add(0x02);
    const DoomMap map = twoRoomsWithReject(bytes);

    // Action
    const DoomSectorReachPair there(map, 0, 1);
    const DoomSectorReachPair back(map, 1, 0);

    // Assert
    EXPECT_TRUE(there.isCovered());
    EXPECT_TRUE(there.isRejected());
    EXPECT_TRUE(back.isCovered());
    EXPECT_FALSE(back.isRejected());
}

TEST(DoomSectorReachPairTest, given_emptyLump_when_pairMade_then_itHasNoBit)
{
    // Arrange
    const DoomMap map = twoRoomsWithReject(java::ArrayList<unsigned char>());

    // Action
    const DoomSectorReachPair pair(map, 1, 0);

    // Assert
    EXPECT_FALSE(pair.isCovered());
    EXPECT_FALSE(pair.isRejected());
}

TEST(DoomSectorReachPairTest, given_twoRooms_when_pairsChecked_then_onlyTwoDifferentSectorsOfTheMapAreValid)
{
    // Arrange
    const DoomMap map = twoRooms();

    // Action and assert
    EXPECT_TRUE(DoomSectorReachPair::isValid(map, 0, 1));
    EXPECT_TRUE(DoomSectorReachPair::isValid(map, 1, 0));
    EXPECT_FALSE(DoomSectorReachPair::isValid(map, 1, 1));
    EXPECT_FALSE(DoomSectorReachPair::isValid(map, 0, 2));
    EXPECT_FALSE(DoomSectorReachPair::isValid(map, -1, 0));
}
