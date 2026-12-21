#ifndef __VSDK_FAKE_SOUND_DEVICE__
#define __VSDK_FAKE_SOUND_DEVICE__

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/media/sound/SoundDevice.h"
#include "vsdk/toolkit/media/sound/SoundSource.h"

/**
A device that asks for its samples only when the test says so
*/
class FakeSoundDevice : public SoundDevice
{
  private:
    bool working;
    SoundSource *source;
    int framesPerPeriod;

  public:
    explicit FakeSoundDevice(bool inWorking) : working(inWorking), source(nullptr), framesPerPeriod(0)
    {
    }

    bool open(int, int, int inFramesPerPeriod, SoundSource *inSource) override
    {
        if (!working)
        {
            return false;
        }
        source = inSource;
        framesPerPeriod = inFramesPerPeriod;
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
        return 44100;
    }

    int getChannels() const override
    {
        return 2;
    }

    int getFramesPerPeriod() const override
    {
        return framesPerPeriod;
    }

    /**
    Asks for some periods
    */
    void play(int periods)
    {
        short *samples = new short[2 * framesPerPeriod];
        for (int i = 0; i < periods; i++)
        {
            source->fill(samples, framesPerPeriod);
        }
        delete[] samples;
    }
};

#endif
