#ifndef __VSDK_STREAMED_PCM_SOUND_OUTPUT__
#define __VSDK_STREAMED_PCM_SOUND_OUTPUT__

#include "java/util/concurrent/atomic/AtomicLong.h"
#include "vsdk/toolkit/media/sound/PcmSoundOutput.h"
#include "vsdk/toolkit/media/sound/SoundSource.h"

class PcmSound;
class SoundDevice;

/**
Plays one `PcmSound` on a `SoundDevice`: the device is opened near the format
of the sound when it starts, and asks this source for the samples, which are
converted to the real format of the device (`PcmSoundConverter`).

After the sound there is silence, until the device is closed with `stop`: it
is heard whole because it ends PERIODS_OF_SILENCE periods after its last
sample, when the buffers between the device and the speakers have played it.

The sound and the device are not owned: they must live as long as the output,
which closes the device when it is destroyed.
*/
class StreamedPcmSoundOutput : public PcmSoundOutput, public SoundSource
{
  public:
    /// The periods of a second: how often the device asks for samples
    static constexpr int PERIODS_PER_SECOND = 50;
    /// The periods given to the device that are not heard yet
    static constexpr int PERIODS_AHEAD = 2;
    /// The periods of silence after the sound, before it ends
    static constexpr int PERIODS_OF_SILENCE = 5;

  private:
    const PcmSound &sound;
    SoundDevice &device;
    bool started;
    /// Where it started, in frames of the sound
    double firstFrame;
    /// The frames of the device given to it since it started
    java::AtomicLong framesGiven;

    StreamedPcmSoundOutput(const StreamedPcmSoundOutput &other);
    StreamedPcmSoundOutput &operator=(const StreamedPcmSoundOutput &other);

  public:
    StreamedPcmSoundOutput(const PcmSound &inSound, SoundDevice &inDevice);
    ~StreamedPcmSoundOutput() override;

    bool start(double seconds) override;
    void stop() override;
    bool isPlaying() const override;
    double getPosition() const override;
    void dispose() override;
    void fill(short *samples, int frames) override;
};

#endif
