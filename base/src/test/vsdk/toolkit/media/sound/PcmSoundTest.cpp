#include <gtest/gtest.h>

#include "java/lang/IllegalArgumentException.h"
#include "vsdk/toolkit/media/sound/PcmSound.h"
#include "vsdk/toolkit/media/sound/SoundTestBytes.h"

/**
The samples of a `PcmSound` in memory, of each number of bits, and its channels.
*/
static void expectSamples(std::initializer_list<float> expected, const PcmSound &sound)
{
    const java::ArrayList<float> samples = sound.getChannelSamples(0);
    ASSERT_EQ(static_cast<long>(expected.size()), samples.size());
    long i = 0;
    for (float value : expected)
    {
        EXPECT_EQ(value, samples.get(i));
        i++;
    }
}

static void expectBytes(std::initializer_list<int> expected, const PcmSound &sound)
{
    ASSERT_EQ(static_cast<long>(expected.size()), sound.getData().size());
    long i = 0;
    for (int value : expected)
    {
        EXPECT_EQ(value, sound.getData().get(i)) << "byte " << i;
        i++;
    }
}

TEST(PcmSoundTest, givesTheSamplesFromMinusOneToOneWhateverTheirBits)
{
    expectSamples({-1.0f, 0.0f, 0.5f}, SoundTestBytes::soundOf(8000, 1, 8, {0, 128, 192}));
    expectSamples({-1.0f, 0.0f, 0.5f}, SoundTestBytes::soundOf(8000, 1, 16, {0, 0x80, 0, 0, 0, 0x40}));
    expectSamples({-1.0f, 0.5f}, SoundTestBytes::soundOf(8000, 1, 24, {0, 0, 0x80, 0, 0, 0x40}));
    expectSamples({-1.0f, 0.5f}, SoundTestBytes::soundOf(8000, 1, 32, {0, 0, 0, 0x80, 0, 0, 0, 0x40}));
}

TEST(PcmSoundTest, measuresItsFrames)
{
    const PcmSound sound = SoundTestBytes::soundOf(4, 2, 16, {1, 2, 3, 4, 5, 6, 7, 8});

    EXPECT_EQ(4, sound.getFrameSize());
    EXPECT_EQ(2, sound.getFrameCount());
    EXPECT_EQ(0.5, sound.getDuration());
    EXPECT_STREQ("4 Hz, 16 bits, stereo", sound.describeFormat().c_str());
    EXPECT_EQ(0.0, SoundTestBytes::soundOf(0, 1, 8, {1, 2}).getDuration());
    EXPECT_STREQ("mono", Audio::nameOfChannels(1).c_str());
    EXPECT_STREQ("6 channels", Audio::nameOfChannels(6).c_str());
}

TEST(PcmSoundTest, joinsMonoSoundsAsTheTracksOfOneAndGivesThemBack)
{
    const PcmSound left = SoundTestBytes::soundOf(8000, 1, 8, {10, 20, 30});
    const PcmSound right = SoundTestBytes::soundOf(8000, 1, 8, {40});
    java::ArrayList<const PcmSound *> tracks;
    tracks.add(&left);
    tracks.add(&right);

    const PcmSound *joined = PcmSound::ofChannels(tracks);
    const PcmSound *first = joined->extractChannel(0);
    const PcmSound *second = joined->extractChannel(1);

    EXPECT_EQ(2, joined->getChannels());
    expectBytes({10, 40, 20, 128, 30, 128}, *joined);
    expectBytes({10, 20, 30}, *first);
    expectBytes({40, 128, 128}, *second);
    delete second;
    delete first;
    delete joined;
}

TEST(PcmSoundTest, doesNotJoinSoundsOfDifferentFormats)
{
    const PcmSound slow = SoundTestBytes::soundOf(8000, 1, 8, {10});
    const PcmSound fast = SoundTestBytes::soundOf(11025, 1, 8, {10});
    java::ArrayList<const PcmSound *> tracks;

    EXPECT_THROW(PcmSound::ofChannels(tracks), java::IllegalArgumentException);
    tracks.add(&slow);
    tracks.add(&fast);
    EXPECT_THROW(PcmSound::ofChannels(tracks), java::IllegalArgumentException);
}

TEST(PcmSoundTest, isMadeOfItsSamplesOf16Bits)
{
    java::ArrayList<short> samples;
    samples.add(1);
    samples.add(-2);
    const PcmSound *sound = PcmSound::ofSamples(8000, 2, samples);

    EXPECT_EQ(8000, sound->getSampleRate());
    EXPECT_EQ(2, sound->getChannels());
    EXPECT_EQ(16, sound->getBitsPerSample());
    EXPECT_EQ(1, sound->getFrameCount());
    expectBytes({1, 0, 0xFE, 0xFF}, *sound);
    delete sound;
}
