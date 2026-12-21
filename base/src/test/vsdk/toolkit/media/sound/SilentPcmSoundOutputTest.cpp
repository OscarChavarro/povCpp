#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/media/sound/PcmSound.h"
#include "vsdk/toolkit/media/sound/PcmSoundPlayer.h"
#include "vsdk/toolkit/media/sound/SilentPcmSoundOutput.h"

namespace
{

/// The output with a clock that the test moves
class SteppedOutput : public SilentPcmSoundOutput
{
  public:
    double time;

    explicit SteppedOutput(double duration) : SilentPcmSoundOutput(duration), time(1000.0)
    {
    }

  protected:
    double now() const override
    {
        return time;
    }
};

}

TEST(SilentPcmSoundOutputTest, aPlayerMovesWithTheClockAndEnds)
{
    java::ArrayList<unsigned char> data;
    for (int i = 0; i < 10; i++)
    {
        data.add(128);
    }
    const PcmSound sound(1, 1, 8, data);
    SteppedOutput output(sound.getDuration());
    PcmSoundPlayer player(sound, output);

    EXPECT_TRUE(player.play());
    output.time += 4.0;
    EXPECT_DOUBLE_EQ(player.getPosition(), 4.0);
    player.pause();
    output.time += 100.0;
    EXPECT_EQ(player.getState(), PcmSoundPlayer::PAUSED);
    EXPECT_DOUBLE_EQ(player.getPosition(), 4.0);
    EXPECT_TRUE(player.play());
    output.time += 5.0;
    EXPECT_DOUBLE_EQ(player.getPosition(), 9.0);
    output.time += 1.0;
    EXPECT_EQ(player.getState(), PcmSoundPlayer::STOPPED);
    EXPECT_DOUBLE_EQ(player.getPosition(), 0.0);
}
