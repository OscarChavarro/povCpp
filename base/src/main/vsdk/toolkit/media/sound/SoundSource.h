#ifndef __VSDK_SOUND_SOURCE__
#define __VSDK_SOUND_SOURCE__

/**
What gives its samples to a `SoundDevice` while they are heard: one sound
(`StreamedPcmSoundOutput`), or a mixer of several ones
*/
class SoundSource
{
  public:
    virtual ~SoundSource();

    /**
    Writes the next frames, of signed samples of 16 bits, one for each channel
    of the device, one after the other. It is called from the thread of the
    device, and has to write every sample, 0 for the silence.
    */
    virtual void fill(short *samples, int frames) = 0;

    /**
    Whether what it gives depends on what happens while it is heard, as the
    sounds of a game: it is asked as late as possible, so that they are heard
    soon. A sound that is known whole is not live, the default: the device may
    take as much of it as it wants when it starts, so that nothing is lost.
    */
    virtual bool isLive() const;
};

#endif
