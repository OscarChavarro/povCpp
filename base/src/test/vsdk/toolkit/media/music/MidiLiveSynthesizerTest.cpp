#include <gtest/gtest.h>

#include "vsdk/toolkit/media/music/FakeSoundDevice.h"
#include "vsdk/toolkit/media/music/MidiEvent.h"
#include "vsdk/toolkit/media/music/MidiEventCommand.h"
#include "vsdk/toolkit/media/music/MidiLiveSynthesizer.h"
#include "vsdk/toolkit/media/music/MidiSynthesizer.h"

namespace
{

/**
Gives the number of each frame while a key is pressed, and silence after it
*/
class CountingSynthesizer : public MidiSynthesizer
{
  public:
    int frame;
    bool pressed;

    CountingSynthesizer() : frame(0), pressed(false)
    {
    }

    void reset(int) override
    {
        frame = 0;
        pressed = false;
    }

    void processEvent(const MidiEvent &event) override
    {
        pressed = event.isKeyPress();
    }

    void setChannelAudible(int, bool) override
    {
    }

    void render(short *samples, int firstFrame, int frames) override
    {
        for (int i = 0; i < frames; i++)
        {
            frame++;
            samples[2 * (firstFrame + i)] = static_cast<short>(pressed ? frame : 0);
            samples[2 * (firstFrame + i) + 1] = static_cast<short>(pressed ? frame : 0);
        }
    }
};

} // namespace

TEST(MidiLiveSynthesizerTest, PlaysTheMessagesAndKeepsTheLastSamples)
{
    // Arrange
    CountingSynthesizer synthesizer;
    FakeSoundDevice device(true);
    MidiLiveSynthesizer engine(synthesizer, device);
    double wave[4];

    // Action
    const bool openBefore = device.isOpen();
    engine.processEvent(MidiEvent::ofChannel(0, MidiEventCommand::NOTE_ON, 0, 60, 100));
    device.play(30);
    engine.readWave(wave, 4);

    // Assert: the wave goes around its samples, and ends in the last frame given
    EXPECT_FALSE(openBefore);
    EXPECT_TRUE(device.isOpen());
    EXPECT_EQ(30 * 441, synthesizer.frame);
    for (int i = 0; i < 4; i++)
    {
        EXPECT_NEAR((30 * 441 - 3 + i) / 32768.0, wave[i], 1.0e-9);
    }
    engine.stop();
    engine.readWave(wave, 4);
    EXPECT_FALSE(device.isOpen());
    EXPECT_NEAR(0.0, wave[3], 1.0e-9);
}

TEST(MidiLiveSynthesizerTest, IsSilentWithoutADevice)
{
    // Arrange
    const int samples = 2 * MidiLiveSynthesizer::WAVE_FRAMES;
    CountingSynthesizer synthesizer;
    FakeSoundDevice device(false);
    MidiLiveSynthesizer engine(synthesizer, device);
    double wave[samples];

    // Action
    engine.processEvent(MidiEvent::ofChannel(0, MidiEventCommand::NOTE_ON, 0, 60, 100));
    engine.readWave(wave, samples);

    // Assert
    EXPECT_NEAR(0.0, wave[0], 1.0e-9);
    EXPECT_NEAR(0.0, wave[samples - 1], 1.0e-9);
}
