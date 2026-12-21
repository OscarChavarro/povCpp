#ifndef __VSDK_FAKE_PCM_SOUND_OUTPUT__
#define __VSDK_FAKE_PCM_SOUND_OUTPUT__

#include "vsdk/toolkit/media/sound/PcmSoundOutput.h"

/**
A `PcmSoundOutput` of the tests, silent, with a clock that the test moves.
*/
class FakePcmSoundOutput : public PcmSoundOutput
{
  private:
    double duration;
    double position;
    bool started;
    bool broken;
    bool disposed;
    int stopCount;

  public:
    explicit FakePcmSoundOutput(double inDuration)
        : duration(inDuration), position(0.0), started(false), broken(false), disposed(false), stopCount(0)
    {
    }

    void advance(double seconds)
    {
        position += seconds;
    }

    void setBroken(bool inBroken)
    {
        broken = inBroken;
    }

    bool isDisposed() const
    {
        return disposed;
    }

    /// The times it was stopped while it was started
    int getStopCount() const
    {
        return stopCount;
    }

    bool start(double seconds) override
    {
        position = seconds;
        started = !broken;
        return started;
    }

    void stop() override
    {
        if (started)
        {
            stopCount++;
        }
        started = false;
    }

    bool isPlaying() const override
    {
        return started && position < duration;
    }

    double getPosition() const override
    {
        return position;
    }

    void dispose() override
    {
        disposed = true;
    }
};

#endif
