#include <initializer_list>

#include <gtest/gtest.h>

#include "java/io/IOException.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/geometry/doom/DoomDemoPersistence.h"
#include "vsdk/toolkit/physics/doom/DoomDemo.h"
#include "vsdk/toolkit/physics/doom/DoomTicCommand.h"

/*
C++ counterpart of Java's `DoomDemoPersistenceTest`: the demos of the Doom
engine: headers of Doom 1.9 (13 bytes), of the long tics (version 111) and
of the demos before Doom 1.4 (7 bytes), each tic with the commands of the
players in the game, and the end marker.
*/
namespace {

const int MARKER = DoomDemoPersistence::END_MARKER;

java::ArrayList<unsigned char> bytesOf(std::initializer_list<int> values)
{
    java::ArrayList<unsigned char> bytes;
    for ( int value : values ) {
        bytes.add(static_cast<unsigned char>(value & 0xFF));
    }
    return bytes;
}

/// The demo of the bytes, owned by the caller; java::IOException goes on to the test
DoomDemo* read(const java::ArrayList<unsigned char>& bytes)
{
    FilePersistenceElement* in = FilePersistenceElement::ofBytes(&bytes.get(0), static_cast<int>(bytes.size()));
    DoomDemo* demo = nullptr;
    try {
        demo = DoomDemoPersistence::importDemo(*in, static_cast<int>(bytes.size()));
    }
    catch ( ... ) {
        delete in;
        throw;
    }
    delete in;
    return demo;
}

}

TEST(DoomDemoPersistenceTest, given_demoOfDoom19_when_read_then_itsHeaderAndCommands)
{
    // Arrange: E1M5 at skill 3, the player 1 alone, 2 tics: running forward turning left, and use
    java::ArrayList<unsigned char> bytes = bytesOf({109, 3, 1, 5, 0, 0, 0, 0, 0, 1, 0, 0, 0,
        0x32, 0xF8, 0x05, 0x01,
        0, 0, 0, DoomTicCommand::USE,
        MARKER});

    // Action
    DoomDemo* demo = read(bytes);

    // Assert
    ASSERT_NE(nullptr, demo);
    EXPECT_EQ(109, demo->getVersion());
    EXPECT_EQ(3, demo->getSkill());
    EXPECT_STREQ("E1M5", demo->getMapName(true).c_str());
    EXPECT_STREQ("MAP05", demo->getMapName(false).c_str());
    EXPECT_EQ(0, demo->getConsolePlayer());
    EXPECT_TRUE(demo->isPlaying(0));
    EXPECT_FALSE(demo->isPlaying(1));
    EXPECT_EQ(1, demo->getPlayerCount());
    EXPECT_EQ(2, demo->getTicCount());
    const DoomTicCommand& first = demo->getCommand(0, 0);
    EXPECT_EQ(0x32, first.getForwardMove());
    EXPECT_EQ(-8, first.getSideMove());
    EXPECT_EQ(0x0500, first.getTurn());
    EXPECT_TRUE(first.isAttacking());
    EXPECT_TRUE(demo->getCommand(1, 0).isUsing());
    delete demo;
}

TEST(DoomDemoPersistenceTest, given_twoPlayersAndLongTics_when_read_then_commandsOfEachPlayerInEachTic)
{
    // Arrange: the players 1 and 3, the view of the player 3, turns of 16 bits
    java::ArrayList<unsigned char> bytes = bytesOf({DoomDemo::LONG_TICS_VERSION, 2, 1, 1, 1, 0, 0, 0, 2, 1, 0, 1, 0,
        0x19, 0, 0x34, 0x12, 0,
        0xE7, 0, 0xCC, 0xFF, 0,
        MARKER});

    // Action
    DoomDemo* demo = read(bytes);

    // Assert
    ASSERT_NE(nullptr, demo);
    EXPECT_EQ(2, demo->getPlayerCount());
    EXPECT_EQ(1, demo->getTicCount());
    EXPECT_EQ(1, demo->getDeathmatch());
    EXPECT_EQ(1, demo->getPlayerIndex(2));
    EXPECT_EQ(0x1234, demo->getCommand(0, 0).getTurn());
    EXPECT_EQ(-0x19, demo->getCommand(0, 1).getForwardMove());
    EXPECT_EQ(-0x34, demo->getCommand(0, 1).getTurn());
    delete demo;
}

TEST(DoomDemoPersistenceTest, given_demoBeforeDoom14_when_read_then_noVersionNorOptions)
{
    // Arrange
    java::ArrayList<unsigned char> bytes = bytesOf({2, 1, 3, 1, 0, 0, 0, 0x19, 0, 0, 0, MARKER});

    // Action
    DoomDemo* demo = read(bytes);

    // Assert
    ASSERT_NE(nullptr, demo);
    EXPECT_EQ(DoomDemo::NO_VERSION, demo->getVersion());
    EXPECT_EQ(2, demo->getSkill());
    EXPECT_STREQ("E1M3", demo->getMapName(true).c_str());
    EXPECT_EQ(1, demo->getTicCount());
    delete demo;
}

TEST(DoomDemoPersistenceTest, given_bytesAfterTheEndMarker_when_read_then_theDemoEndsAtTheMarker)
{
    // Arrange: 1 tic, the marker and 4 more bytes
    java::ArrayList<unsigned char> bytes = bytesOf({109, 3, 1, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0,
        0x19, 0, 0, 0, MARKER, 1, 2, 3, 4});

    // Action
    DoomDemo* demo = read(bytes);

    // Assert
    ASSERT_NE(nullptr, demo);
    EXPECT_EQ(1, demo->getTicCount());
    delete demo;
}

TEST(DoomDemoPersistenceTest, given_otherEngineOrNoMarkerOrNobody_when_read_then_nullOrFails)
{
    // Arrange
    java::ArrayList<unsigned char> otherEngine = bytesOf({202, 3, 1, 1, MARKER});
    java::ArrayList<unsigned char> noMarker = bytesOf({109, 3, 1, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0x19, 0, 0, 0, 0x19});
    java::ArrayList<unsigned char> nobody = bytesOf({109, 3, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, MARKER});

    // Action and assert
    EXPECT_EQ(nullptr, read(otherEngine));
    EXPECT_THROW(delete read(noMarker), java::IOException);
    EXPECT_THROW(delete read(nobody), java::IOException);
}
