#include <gtest/gtest.h>

#include "vsdk/toolkit/media/sound/SoundDevice.h"
#include "vsdk/toolkit/media/sound/SoundTestBytes.h"
#include "vsdk/toolkit/media/sound/StreamedPcmSoundOutput.h"

namespace
{

/**
A device without a thread, which the test asks for samples, of a fixed format,
0 to take the one asked for
*/
class FakeSoundDevice : public SoundDevice
{
  private:
    int fixedRate;
    int fixedChannels;
    int sampleRate;
    int channels;
    int framesPerPeriod;
    SoundSource *source;

  public:
    FakeSoundDevice(int inFixedRate, int inFixedChannels)
        : fixedRate(inFixedRate), fixedChannels(inFixedChannels), sampleRate(0), channels(0), framesPerPeriod(0),
          source(nullptr)
    {
    }

    void ask(int frames)
    {
        java::ArrayList<short> samples;
        for (int i = 0; i < frames * channels; i++)
        {
            samples.add(0);
        }
        source->fill(&samples.get(0), frames);
    }

    void expect(std::initializer_list<int> expected)
    {
        const int count = static_cast<int>(expected.size());
        java::ArrayList<short> samples;
        for (int i = 0; i < count; i++)
        {
            samples.add(0);
        }
        source->fill(&samples.get(0), count / channels);
        int i = 0;
        for (int value : expected)
        {
            EXPECT_EQ(value, samples.get(i)) << "sample " << i;
            i++;
        }
    }

    bool open(int inSampleRate, int inChannels, int inFramesPerPeriod, SoundSource *inSource) override
    {
        sampleRate = fixedRate > 0 ? fixedRate : inSampleRate;
        channels = fixedChannels > 0 ? fixedChannels : inChannels;
        framesPerPeriod = inFramesPerPeriod;
        source = inSource;
        return true;
    }

    void close() override
    {
        source = nullptr;
    }

    bool isOpen() const override
    {
        return source != nullptr;
    }

    int getSampleRate() const override
    {
        return sampleRate;
    }

    int getChannels() const override
    {
        return channels;
    }

    int getFramesPerPeriod() const override
    {
        return framesPerPeriod;
    }
};

} // namespace

/**
The samples that `StreamedPcmSoundOutput` gives to a device of each format, and its clock.
*/
TEST(StreamedPcmSoundOutputTest, givesTheSamplesOfTheSoundAndThenSilence)
{
    const PcmSound sound = SoundTestBytes::soundOf(100, 1, 8, {0, 128, 255});
    FakeSoundDevice device(0, 0);
    StreamedPcmSoundOutput output(sound, device);

    EXPECT_TRUE(output.start(0.0));

    EXPECT_EQ(100, device.getSampleRate());
    EXPECT_EQ(100 / StreamedPcmSoundOutput::PERIODS_PER_SECOND, device.getFramesPerPeriod());
    device.expect({-32768, 0, 127 * 256, 0, 0});
}

TEST(StreamedPcmSoundOutputTest, keepsTheSamplesOf16Bits)
{
    const PcmSound sound = SoundTestBytes::soundOf(100, 1, 16, {0x34, 0x12, 0xFF, 0x7F, 0xFF, 0xFF});
    FakeSoundDevice device(0, 0);
    StreamedPcmSoundOutput output(sound, device);

    output.start(0.0);

    device.expect({0x1234, 0x7FFF, -1});
}

TEST(StreamedPcmSoundOutputTest, startsFromAPosition)
{
    const PcmSound sound = SoundTestBytes::soundOf(100, 1, 8, {0, 128, 255});
    FakeSoundDevice device(0, 0);
    StreamedPcmSoundOutput output(sound, device);

    output.start(0.01);

    device.expect({0, 127 * 256});
}

TEST(StreamedPcmSoundOutputTest, interpolatesWhenTheDeviceHasAnotherSampleRate)
{
    const PcmSound sound = SoundTestBytes::soundOf(100, 1, 8, {128, 192, 128});
    FakeSoundDevice device(200, 0);
    StreamedPcmSoundOutput output(sound, device);

    output.start(0.0);

    device.expect({0, 8192, 16384, 8192, 0, 0});
}

TEST(StreamedPcmSoundOutputTest, placesTheChannelsOfTheSoundInTheOnesOfTheDevice)
{
    const PcmSound oneChannel = SoundTestBytes::soundOf(100, 1, 8, {192});
    const PcmSound twoChannels = SoundTestBytes::soundOf(100, 2, 8, {192, 128});
    FakeSoundDevice stereo(0, 2);
    FakeSoundDevice mono(0, 1);
    FakeSoundDevice wide(0, 3);
    StreamedPcmSoundOutput toStereo(oneChannel, stereo);
    StreamedPcmSoundOutput toMono(twoChannels, mono);
    StreamedPcmSoundOutput toWide(twoChannels, wide);

    toStereo.start(0.0);
    toMono.start(0.0);
    toWide.start(0.0);

    stereo.expect({16384, 16384});
    mono.expect({8192});
    wide.expect({16384, 0, 0});
}

TEST(StreamedPcmSoundOutputTest, countsWhatIsHeardAndEndsAfterTheSilenceThatLetsTheBuffersPlay)
{
    const PcmSound sound(100, 1, 8, SoundTestBytes::zeros(10));
    FakeSoundDevice device(0, 0);
    StreamedPcmSoundOutput output(sound, device);

    EXPECT_FALSE(output.isPlaying());
    output.start(0.02);
    device.ask(4);
    EXPECT_EQ(0.02, output.getPosition());
    device.ask(5);
    EXPECT_DOUBLE_EQ(0.07, output.getPosition());
    device.ask(12);
    EXPECT_TRUE(output.isPlaying());
    device.ask(2);
    EXPECT_FALSE(output.isPlaying());
    output.stop();
    EXPECT_FALSE(device.isOpen());
}
