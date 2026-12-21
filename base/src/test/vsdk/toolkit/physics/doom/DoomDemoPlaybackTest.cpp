#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/scene/WalkCommand.h"
#include "vsdk/toolkit/physics/doom/DoomDemo.h"
#include "vsdk/toolkit/physics/doom/DoomDemoPlayback.h"
#include "vsdk/toolkit/physics/doom/DoomTicCommand.h"

/*
C++ counterpart of Java's `DoomDemoPlaybackTest`: the playback of a demo of
two players (1 and 2) with the view of the player 2, 2 tics: the commands of
the player 2 move forward 1 and 2.
*/
namespace {

DoomDemo createDemo()
{
    java::ArrayList<DoomTicCommand> commands;
    for ( int tic = 1; tic <= 2; tic++ ) {
        commands.add(DoomTicCommand(-tic, 0, 0, 0));
        commands.add(DoomTicCommand(tic, 0, 0, 0));
    }
    const bool playing[DoomDemo::MAXIMUM_PLAYERS] = {true, true, false, false};
    return DoomDemo(109, 3, 1, 1, 0, false, false, false, 1, playing, commands);
}

}

TEST(DoomDemoPlaybackTest, given_demo_when_played_then_commandsOfThePlayerOfTheViewThenNone)
{
    // Arrange
    const DoomDemo demo = createDemo();
    DoomDemoPlayback playback(&demo);

    // Action
    const WalkCommand* first = playback.nextCommand();
    const WalkCommand* second = playback.nextCommand();
    const WalkCommand* none = playback.nextCommand();

    // Assert
    ASSERT_NE(nullptr, first);
    ASSERT_NE(nullptr, second);
    EXPECT_EQ(1, first->getForwardMove());
    EXPECT_EQ(2, second->getForwardMove());
    EXPECT_EQ(nullptr, none);
    EXPECT_EQ(2, playback.getTic());
    EXPECT_TRUE(playback.isFinished());
}
