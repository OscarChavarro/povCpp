#include <gtest/gtest.h>

#include "vsdk/toolkit/media/sound/PcmSoundConverter.h"
#include "vsdk/toolkit/media/sound/SoundTestBytes.h"

/**
The tests of PcmSoundConverter, with their helper.
*/
class PcmSoundConverterTest : public ::testing::Test
{
  protected:
    static void expectConverted(const PcmSound &sound, int rate, int channels, std::initializer_list<int> expected);
};

void PcmSoundConverterTest::expectConverted(const PcmSound &sound, int rate, int channels,
                                            std::initializer_list<int> expected)
{
    const PcmSound *converted = PcmSoundConverter::convert(sound, rate, channels);
    EXPECT_EQ(rate, converted->getSampleRate());
    EXPECT_EQ(channels, converted->getChannels());
    EXPECT_EQ(16, converted->getBitsPerSample());
    ASSERT_EQ(static_cast<int>(expected.size()), converted->getFrameCount() * channels);
    int at = 0;
    for (int value : expected)
    {
        EXPECT_EQ(value, static_cast<int>(converted->getSample(at / channels, at % channels) * 32768.0)) << at;
        at++;
    }
    delete converted;
}

TEST_F(PcmSoundConverterTest, interpolatesAMonoSoundInEveryChannel)
{
    const PcmSound sound = SoundTestBytes::soundOf(100, 1, 8, { 128, 130, 126 });
    expectConverted(sound, 200, 2, { 0, 0, 256, 256, 512, 512, 0, 0, -512, -512, -512, -512 });
    expectConverted(sound, 100, 1, { 0, 512, -512 });
    expectConverted(sound, 50, 1, { 0 });
}

TEST_F(PcmSoundConverterTest, fitsTheChannels)
{
    const PcmSound sound = SoundTestBytes::soundOf(100, 2, 8, { 130, 134 });
    expectConverted(sound, 100, 1, { 1024 });
    expectConverted(sound, 100, 2, { 512, 1536 });
    expectConverted(sound, 100, 3, { 512, 1536, 0 });
}

TEST_F(PcmSoundConverterTest, isSilentAfterTheEnd)
{
    const PcmSound sound = SoundTestBytes::soundOf(100, 1, 8, { 255 });
    EXPECT_EQ(127 * 256, PcmSoundConverter::sampleAt(sound, 0.5, 0, 1));
    EXPECT_EQ(0, PcmSoundConverter::sampleAt(sound, 1.0, 0, 1));
}

TEST_F(PcmSoundConverterTest, hasNoSamplesWithoutASampleRate)
{
    expectConverted(SoundTestBytes::soundOf(0, 1, 8, { 255, 0 }), 100, 1, {});
    expectConverted(SoundTestBytes::soundOf(100, 1, 8, { 255, 0 }), 0, 1, {});
}
