#include <gtest/gtest.h>

#include "java/lang/IllegalArgumentException.h"
#include "vsdk/toolkit/media/sound/PcmSound.h"
#include "vsdk/toolkit/media/sound/SoundDevice.h"
#include "vsdk/toolkit/media/sound/SoundMixer.h"
#include "vsdk/toolkit/media/sound/SoundTestBytes.h"

/**
The tests of SoundMixer, with a device and the sources that it mixes.
*/
class SoundMixerTest : public ::testing::Test
{
  protected:
    static const int RATE = 44100;

    /**
    What happened to a device, which its mixer deletes
    */
    struct DeviceLog
    {
        int opens;
        int closes;
        int sampleRate;
        int channels;
        int framesPerPeriod;
        bool deleted;
    };

    /**
    A device that only remembers what it is asked: the tests call fill
    */
    class QuietDevice : public SoundDevice
    {
      private:
        DeviceLog &log;
        bool present;
        int channels;

      public:
        QuietDevice(DeviceLog &inLog, bool inPresent, int inChannels);
        ~QuietDevice() override;
        bool open(int sampleRate, int inChannels, int framesPerPeriod, SoundSource *source) override;
        void close() override;
        bool isOpen() const override;
        int getSampleRate() const override;
        int getChannels() const override;
        int getFramesPerPeriod() const override;
    };

    /**
    The same value in every sample
    */
    class ConstantSource : public SoundSource
    {
      private:
        short value;

      public:
        explicit ConstantSource(short inValue);
        void fill(short *samples, int frames) override;
    };

    DeviceLog log;

    SoundMixerTest();
    SoundDevice *quiet(int channels);
    static PcmSound *soundOf(int channels, std::initializer_list<int> values);
    static void expect(SoundMixer &mixer, int channels, std::initializer_list<int> expected);
};

SoundMixerTest::QuietDevice::QuietDevice(DeviceLog &inLog, bool inPresent, int inChannels)
    : log(inLog), present(inPresent), channels(inChannels)
{
}

SoundMixerTest::QuietDevice::~QuietDevice()
{
    log.deleted = true;
}

bool SoundMixerTest::QuietDevice::open(int sampleRate, int inChannels, int framesPerPeriod, SoundSource *)
{
    if (!present)
    {
        return false;
    }
    log.opens++;
    log.sampleRate = sampleRate;
    log.channels = inChannels;
    log.framesPerPeriod = framesPerPeriod;
    return true;
}

void SoundMixerTest::QuietDevice::close()
{
    log.closes++;
}

bool SoundMixerTest::QuietDevice::isOpen() const
{
    return log.opens > log.closes;
}

int SoundMixerTest::QuietDevice::getSampleRate() const
{
    return log.sampleRate;
}

int SoundMixerTest::QuietDevice::getChannels() const
{
    return channels;
}

int SoundMixerTest::QuietDevice::getFramesPerPeriod() const
{
    return log.framesPerPeriod;
}

SoundMixerTest::ConstantSource::ConstantSource(short inValue) : value(inValue)
{
}

void SoundMixerTest::ConstantSource::fill(short *samples, int frames)
{
    for (int i = 0; i < frames * 2; i++)
    {
        samples[i] = value;
    }
}

SoundMixerTest::SoundMixerTest() : log()
{
}

SoundDevice *SoundMixerTest::quiet(int channels)
{
    return new QuietDevice(log, true, channels);
}

PcmSound *SoundMixerTest::soundOf(int channels, std::initializer_list<int> values)
{
    java::ArrayList<short> samples;
    for (int value : values)
    {
        samples.add(static_cast<short>(value));
    }
    return PcmSound::ofSamples(RATE, channels, samples);
}

/**
What the next frames of the device are; it had other samples before
*/
void SoundMixerTest::expect(SoundMixer &mixer, int channels, std::initializer_list<int> expected)
{
    java::ArrayList<short> samples;
    for (size_t i = 0; i < expected.size(); i++)
    {
        samples.add(1234);
    }
    mixer.fill(&samples.get(0), static_cast<int>(expected.size()) / channels);
    int at = 0;
    for (int value : expected)
    {
        EXPECT_EQ(value, samples.get(at)) << "sample " << at;
        at++;
    }
}

/**
The values that SDL_mixer 2.0.4 gives: the panning multiplies in floating
point and truncates
*/
TEST_F(SoundMixerTest, pansAChannelAsSdlMixer)
{
    const PcmSound *tens = soundOf(2, { 10000, 10000, 10000, 10000, -10000, -10000 });
    SoundMixer mixer(quiet(2));
    ASSERT_TRUE(mixer.open(RATE, 1024));

    mixer.playChannel(0, *tens);
    mixer.setPanning(0, 100, 200);
    expect(mixer, 2, { 3921, 7843 });
    mixer.setPanning(0, 254, 255);
    expect(mixer, 2, { 9960, 10000, -9960, -10000 });
    EXPECT_FALSE(mixer.isPlaying(0));
    delete tens;
}

TEST_F(SoundMixerTest, forgetsThePanningOfAChannelThatStops)
{
    const PcmSound *tens = soundOf(2, { 10000, 10000, 10000, 10000 });
    SoundMixer mixer(quiet(2));
    ASSERT_TRUE(mixer.open(RATE, 1024));

    mixer.playChannel(0, *tens);
    mixer.setPanning(0, 0, 0);
    mixer.playChannel(0, *tens);
    expect(mixer, 2, { 10000, 10000 });
    mixer.setPanning(0, 0, 0);
    expect(mixer, 2, { 0, 0, 0, 0 });
    mixer.playChannel(0, *tens);
    expect(mixer, 2, { 10000, 10000 });
    mixer.haltChannel(0);
    EXPECT_FALSE(mixer.isPlaying(0));
    expect(mixer, 2, { 0, 0 });
    delete tens;
}

TEST_F(SoundMixerTest, addsTheChannelsWithSaturation)
{
    const PcmSound *loud = soundOf(2, { 30000, -30000 });
    SoundMixer mixer(quiet(2));
    ASSERT_TRUE(mixer.open(RATE, 1024));

    mixer.playChannel(0, *loud);
    mixer.playChannel(1, *loud);
    expect(mixer, 2, { 32767, -32768, 0, 0 });
    EXPECT_FALSE(mixer.isPlaying(0));
    EXPECT_FALSE(mixer.isPlaying(1));
    delete loud;
}

TEST_F(SoundMixerTest, playsAMonoSoundAtBothSides)
{
    const PcmSound *mono = soundOf(1, { 100, -200 });
    SoundMixer mixer(quiet(2));
    ASSERT_TRUE(mixer.open(RATE, 1024));

    mixer.playChannel(15, *mono);
    expect(mixer, 2, { 100, 100, -200, -200, 0, 0 });
    delete mono;
}

TEST_F(SoundMixerTest, takesOnlySoundsOf16BitsOfOneOrTwoChannels)
{
    const PcmSound bytes = SoundTestBytes::soundOf(RATE, 1, 8, { 128, 255 });
    const PcmSound *three = soundOf(3, { 1, 2, 3 });
    const PcmSound *empty = soundOf(2, {});
    SoundMixer mixer(quiet(2));

    EXPECT_THROW(mixer.playChannel(0, bytes), java::IllegalArgumentException);
    EXPECT_THROW(mixer.playChannel(0, *three), java::IllegalArgumentException);
    mixer.playChannel(0, *empty);
    EXPECT_FALSE(mixer.isPlaying(0));
    delete three;
    delete empty;
}

TEST_F(SoundMixerTest, mixesTheMusicTheChannelsAndTheEffectsUntilTheLastClose)
{
    const PcmSound *tens = soundOf(2, { 10000, 10000, 10000, 10000, 10000, 10000 });
    ConstantSource music(5);
    ConstantSource effect(7);
    ConstantSource loud(32000);
    SoundMixer mixer(quiet(2));
    ASSERT_TRUE(mixer.open(RATE, 1024));
    ASSERT_TRUE(mixer.open(22050, 512));
    EXPECT_EQ(1, log.opens);
    EXPECT_EQ(2, log.channels);
    EXPECT_EQ(1024, log.framesPerPeriod);
    EXPECT_EQ(+RATE, mixer.getSampleRate());

    mixer.setMusic(&music);
    mixer.addEffect(&effect);
    mixer.playChannel(3, *tens);
    expect(mixer, 2, { 10012, 10012 });
    mixer.addEffect(&loud);
    expect(mixer, 2, { 32767, 32767 });
    mixer.removeEffect(&loud);
    expect(mixer, 2, { 10012, 10012, 12, 12 });

    mixer.close();
    EXPECT_TRUE(mixer.isOpen());
    EXPECT_EQ(0, log.closes);
    mixer.close();
    EXPECT_FALSE(mixer.isOpen());
    EXPECT_EQ(0, mixer.getSampleRate());
    EXPECT_EQ(1, log.closes);
    mixer.close();
    EXPECT_EQ(1, log.closes);
    expect(mixer, 2, { 0, 0 });
    delete tens;
}

TEST_F(SoundMixerTest, fitsTheTwoSidesInTheChannelsOfTheDevice)
{
    const PcmSound *sides = soundOf(2, { 100, 300, 100, 300 });
    SoundMixer mono(quiet(1));
    ASSERT_TRUE(mono.open(RATE, 1024));
    mono.playChannel(0, *sides);
    expect(mono, 1, { 200, 200, 0 });

    SoundMixer surround(quiet(4));
    ASSERT_TRUE(surround.open(RATE, 1024));
    surround.playChannel(0, *sides);
    expect(surround, 4, { 100, 300, 0, 0, 100, 300, 0, 0 });
    delete sides;
}

TEST_F(SoundMixerTest, ownsItsDevice)
{
    SoundMixer *mixer = new SoundMixer(quiet(2));
    EXPECT_FALSE(mixer->isOpen());
    EXPECT_TRUE(mixer->isLive());
    delete mixer;
    EXPECT_TRUE(log.deleted);

    SoundMixer missing(new QuietDevice(log, false, 2));
    EXPECT_FALSE(missing.open(RATE, 1024));
    EXPECT_FALSE(missing.isOpen());
}

TEST_F(SoundMixerTest, givesThePeriodsAndTheVolumes)
{
    EXPECT_EQ(1024, SoundMixer::framesOfPeriod(44100, 28));
    EXPECT_EQ(2048, SoundMixer::framesOfPeriod(44100, 70));
    EXPECT_EQ(4096, SoundMixer::framesOfPeriod(44100, 100));
    EXPECT_EQ(1024, SoundMixer::framesOfPeriod(1024, 1000));
    EXPECT_EQ(1, SoundMixer::framesOfPeriod(8000, 0));

    short samples[3] = { 100, -101, 32767 };
    SoundMixer::scale(samples, 3, SoundMixer::MAX_VOLUME);
    EXPECT_EQ(32767, samples[2]);
    SoundMixer::scale(samples, 3, 64);
    EXPECT_EQ(50, samples[0]);
    EXPECT_EQ(-50, samples[1]);
    EXPECT_EQ(16383, samples[2]);
    SoundMixer::silence(samples, 2);
    EXPECT_EQ(0, samples[1]);
    EXPECT_EQ(16383, samples[2]);
}
