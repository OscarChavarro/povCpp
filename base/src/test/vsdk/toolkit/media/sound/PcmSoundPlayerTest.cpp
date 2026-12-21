#include <gtest/gtest.h>

#include "vsdk/toolkit/media/sound/FakePcmSoundOutput.h"
#include "vsdk/toolkit/media/sound/PcmSoundPlayer.h"
#include "vsdk/toolkit/media/sound/SoundTestBytes.h"

/**
The states and the positions of a `PcmSoundPlayer` over an output whose clock
the test moves, with a sound of two seconds.
*/
class PcmSoundPlayerTest : public ::testing::Test
{
  protected:
    PcmSound sound;
    FakePcmSoundOutput output;
    PcmSoundPlayer player;

    PcmSoundPlayerTest() : sound(10, 1, 8, SoundTestBytes::zeros(20)), output(2.0), player(sound, output) {}
};

TEST_F(PcmSoundPlayerTest, playsPausesAndGoesOnFromThere)
{
    EXPECT_EQ(2.0, player.getDuration());
    EXPECT_EQ(+PcmSoundPlayer::STOPPED, player.getState());
    EXPECT_TRUE(player.play());
    output.advance(0.5);
    EXPECT_EQ(0.5, player.getPosition());
    player.pause();
    EXPECT_FALSE(output.isPlaying());
    EXPECT_EQ(+PcmSoundPlayer::PAUSED, player.getState());
    EXPECT_EQ(0.5, player.getPosition());
    player.play();
    output.advance(0.25);
    EXPECT_EQ(+PcmSoundPlayer::PLAYING, player.getState());
    EXPECT_EQ(0.75, player.getPosition());
}

TEST_F(PcmSoundPlayerTest, isStoppedAtItsStartAfterItsEnd)
{
    player.play();
    output.advance(2.5);

    EXPECT_EQ(+PcmSoundPlayer::STOPPED, player.getState());
    EXPECT_EQ(0.0, player.getPosition());
    EXPECT_EQ(1, output.getStopCount());
}

TEST_F(PcmSoundPlayerTest, goesToAPositionInEachState)
{
    player.seek(0.0);
    EXPECT_EQ(+PcmSoundPlayer::STOPPED, player.getState());
    player.seek(1.0);
    EXPECT_EQ(+PcmSoundPlayer::PAUSED, player.getState());
    player.play();
    player.seek(1.5);
    EXPECT_EQ(+PcmSoundPlayer::PLAYING, player.getState());
    EXPECT_EQ(1.5, player.getPosition());
    player.pause();
    player.seek(9.0);
    EXPECT_EQ(2.0, player.getPosition());
    player.play();
    EXPECT_EQ(0.0, player.getPosition());
    player.stop();
    EXPECT_EQ(+PcmSoundPlayer::STOPPED, player.getState());
}

TEST_F(PcmSoundPlayerTest, doesNotPlayWithoutADeviceOrWithoutSamples)
{
    output.setBroken(true);
    const PcmSound silence(10, 1, 8, SoundTestBytes::zeros(0));
    FakePcmSoundOutput silentOutput(0.0);
    PcmSoundPlayer empty(silence, silentOutput);

    EXPECT_FALSE(player.play());
    EXPECT_EQ(+PcmSoundPlayer::STOPPED, player.getState());
    EXPECT_FALSE(empty.play());
    player.dispose();
    EXPECT_TRUE(output.isDisposed());
}
