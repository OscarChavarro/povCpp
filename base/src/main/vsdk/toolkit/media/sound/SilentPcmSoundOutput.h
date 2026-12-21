#ifndef __VSDK_SILENT_PCM_SOUND_OUTPUT__
#define __VSDK_SILENT_PCM_SOUND_OUTPUT__

#include "vsdk/toolkit/media/sound/PcmSoundOutput.h"

/**
A `PcmSoundOutput` that plays a sound in silence, with the clock of the
system: for a program without a sound library, whose player then moves as if
it was heard.
*/
class SilentPcmSoundOutput : public PcmSoundOutput
{
  private:
    double duration;
    bool started;
    /// Where the sound was when it started, and the time then, in seconds
    double firstPosition;
    double startTime;

  protected:
    /**
    The clock, in seconds
    */
    virtual double now() const;

  public:
    /**
    The length of the sound, in seconds
    */
    explicit SilentPcmSoundOutput(double inDuration);

    bool start(double seconds) override;
    void stop() override;
    bool isPlaying() const override;
    double getPosition() const override;
    void dispose() override;
};

#endif
