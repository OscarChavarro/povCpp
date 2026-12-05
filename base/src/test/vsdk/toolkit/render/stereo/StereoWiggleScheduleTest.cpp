#include <gtest/gtest.h>

#include "vsdk/toolkit/render/stereo/StereoWiggleSchedule.h"

TEST(StereoWiggleScheduleTest, given_frame_when_channelsAsked_then_onlyTheScheduledOneOnce)
{
    // 1. Arrange
    StereoWiggleSchedule schedule(1.0e9);

    // Action
    schedule.beginFrame();
    bool right = schedule.showChannel(StereoWiggleSchedule::RIGHT_CHANNEL);
    bool left = schedule.showChannel(StereoWiggleSchedule::LEFT_CHANNEL);
    bool leftAgain = schedule.showChannel(StereoWiggleSchedule::LEFT_CHANNEL);

    // Assert
    EXPECT_FALSE(right);
    EXPECT_TRUE(left);
    EXPECT_FALSE(leftAgain);
    EXPECT_FALSE(schedule.isInFrame());
    EXPECT_EQ(schedule.getChannelToShow(), StereoWiggleSchedule::LEFT_CHANNEL);
}

TEST(StereoWiggleScheduleTest, given_expiredTime_when_channelShown_then_nextFrameShowsTheOther)
{
    // 1. Arrange
    StereoWiggleSchedule schedule(-1.0);

    // Action
    schedule.beginFrame();
    bool first = schedule.showChannel(StereoWiggleSchedule::LEFT_CHANNEL);
    schedule.endFrame();
    schedule.beginFrame();
    bool second = schedule.showChannel(StereoWiggleSchedule::RIGHT_CHANNEL);

    // Assert
    EXPECT_TRUE(first);
    EXPECT_TRUE(second);
    EXPECT_EQ(schedule.getChannelToShow(), StereoWiggleSchedule::LEFT_CHANNEL);
}

TEST(StereoWiggleScheduleTest, given_noFrame_when_channelAsked_then_notShown)
{
    // 1. Arrange
    StereoWiggleSchedule schedule(1.0);

    // Action
    bool shown = schedule.showChannel(StereoWiggleSchedule::LEFT_CHANNEL);

    // Assert
    EXPECT_FALSE(shown);
}
