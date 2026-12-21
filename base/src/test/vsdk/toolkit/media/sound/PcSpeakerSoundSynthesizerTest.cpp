#include <gtest/gtest.h>

#include "vsdk/toolkit/media/sound/PcSpeakerSoundSynthesizer.h"
#include "vsdk/toolkit/media/sound/SoundTestBytes.h"

/**
The tests of PcSpeakerSoundSynthesizer, with their helpers.
*/
class PcSpeakerSoundSynthesizerTest : public ::testing::Test
{
  protected:
    /// A sample rate at which the tone 1 (175 Hz) changes its sign every 20 samples
    static const int RATE = 7000;

    static PcmSound play(std::initializer_list<int> tones, int rate);

    /**
    The signed sample of 16 bits of a frame
    */
    static int sampleAt(const PcmSound &sound, int frame);
};

PcmSound PcSpeakerSoundSynthesizerTest::play(std::initializer_list<int> tones, int rate)
{
    const PcmSound *sound = PcSpeakerSoundSynthesizer::toPcmSound(PcSpeakerSound(SoundTestBytes::of(tones)), rate);
    const PcmSound copy(*sound);
    delete sound;
    return copy;
}

int PcSpeakerSoundSynthesizerTest::sampleAt(const PcmSound &sound, int frame)
{
    return static_cast<int>(sound.getSample(frame, 0) * 32768.0);
}

TEST_F(PcSpeakerSoundSynthesizerTest, givesTheFrequenciesOfTheTableOfDmx)
{
    // Action and assert: the timer over the divisor, rounded down; 0 for the silence and out of the table
    EXPECT_EQ(128, PcSpeakerSoundSynthesizer::getToneCount());
    EXPECT_EQ(0, PcSpeakerSoundSynthesizer::frequencyOf(0));
    EXPECT_EQ(175, PcSpeakerSoundSynthesizer::frequencyOf(1));
    EXPECT_EQ(6665, PcSpeakerSoundSynthesizer::frequencyOf(127));
    EXPECT_EQ(0, PcSpeakerSoundSynthesizer::frequencyOf(128));
    EXPECT_EQ(0, PcSpeakerSoundSynthesizer::frequencyOf(255));
}

TEST_F(PcSpeakerSoundSynthesizerTest, roundsTheDurationOfATone)
{
    // Action and assert: 1000 / 140 is 7 milliseconds, and then the samples are rounded down
    EXPECT_EQ(7, +PcSpeakerSoundSynthesizer::TONE_MILLISECONDS);
    EXPECT_EQ(77, PcSpeakerSoundSynthesizer::samplesPerTone(11025));
    EXPECT_EQ(308, PcSpeakerSoundSynthesizer::samplesPerTone(44100));
    EXPECT_EQ(49, PcSpeakerSoundSynthesizer::samplesPerTone(RATE));
}

TEST_F(PcSpeakerSoundSynthesizerTest, playsTheSilence)
{
    // Action
    const PcmSound pcm = play({0, 0, 200}, 11025);

    // Assert: mono, 16 bits, 77 samples per tone, all of them 0
    EXPECT_EQ(11025, pcm.getSampleRate());
    EXPECT_EQ(1, pcm.getChannels());
    EXPECT_EQ(16, pcm.getBitsPerSample());
    EXPECT_EQ(3 * 77, pcm.getFrameCount());
    for (int i = 0; i < pcm.getFrameCount(); i++)
    {
        EXPECT_EQ(0, sampleAt(pcm, i));
    }
}

TEST_F(PcSpeakerSoundSynthesizerTest, playsTheSquareWaveOfATone)
{
    // Action
    const PcmSound pcm = play({1}, RATE);

    // Assert: 20 samples up, 20 down, and up again, as little endian bytes
    EXPECT_EQ(49, pcm.getFrameCount());
    for (int i = 0; i < 49; i++)
    {
        EXPECT_EQ((i / 20) % 2 == 0 ? 0x2000 : -0x2000, sampleAt(pcm, i));
    }
    EXPECT_EQ(0x00, pcm.getData().get(0));
    EXPECT_EQ(0x20, pcm.getData().get(1));
    EXPECT_EQ(0x00, pcm.getData().get(40));
    EXPECT_EQ(0xE0, pcm.getData().get(41));
}

TEST_F(PcSpeakerSoundSynthesizerTest, resetsThePhaseWhenTheFrequencyChanges)
{
    // Action: the same tone twice, and with a silence between them
    const PcmSound repeated = play({1, 1}, RATE);
    const PcmSound separated = play({1, 0, 1}, RATE);

    // Assert: the repeated tone goes on with its wave (the sample 60 is down), the separated one starts again
    EXPECT_EQ(-0x2000, sampleAt(repeated, 60));
    EXPECT_EQ(0, sampleAt(separated, 60));
    EXPECT_EQ(0x2000, sampleAt(separated, 98 + 11));
    EXPECT_EQ(-0x2000, sampleAt(separated, 98 + 20));
}

TEST_F(PcSpeakerSoundSynthesizerTest, givesASampleOfTheSquareWave)
{
    EXPECT_EQ(0x2000, PcSpeakerSoundSynthesizer::squareWaveAt(0, 175, RATE));
    EXPECT_EQ(0x2000, PcSpeakerSoundSynthesizer::squareWaveAt(19, 175, RATE));
    EXPECT_EQ(-0x2000, PcSpeakerSoundSynthesizer::squareWaveAt(20, 175, RATE));
    EXPECT_EQ(0x2000, PcSpeakerSoundSynthesizer::squareWaveAt(40, 175, RATE));
    EXPECT_EQ(0, PcSpeakerSoundSynthesizer::squareWaveAt(20, 0, RATE));
    // More than 32 bits while it is counted
    EXPECT_EQ(0x2000, PcSpeakerSoundSynthesizer::squareWaveAt(4000000000LL, 175, RATE));
}
