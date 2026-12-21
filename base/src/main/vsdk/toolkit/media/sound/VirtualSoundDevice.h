#ifndef __VSDK_VIRTUAL_SOUND_DEVICE__
#define __VSDK_VIRTUAL_SOUND_DEVICE__

#include "vsdk/toolkit/media/sound/SoundDevice.h"
#include "vsdk/toolkit/media/sound/SoundMixer.h"
#include "vsdk/toolkit/media/sound/SoundSource.h"

/**
A `SoundDevice` that is not a sound card: what its source gives is heard in a
`SoundMixer`, over its channels and with a volume of its own. It is for what
opens a device and gives it its samples, as `MidiSequencer`, when the card is
already open and has other sounds. The device of a platform is the one of
`NativeSoundDevice`.

The mixer is not owned, and has to be open before this device: the sample rate
and the periods are the ones of the mixer, whatever `open` asks for.
*/
class VirtualSoundDevice : public SoundDevice, public SoundSource
{
  private:
    SoundMixer &mixer;
    /// The source, not owned, or null when the device is closed
    SoundSource *source;
    /**
    The format of the mixer when the device was opened: to ask for it again
    would take the lock of the mixer, which its thread has while it waits for
    the one of the source
    */
    int sampleRate;
    int framesPerPeriod;
    int volume;

    VirtualSoundDevice(const VirtualSoundDevice &other);
    VirtualSoundDevice &operator=(const VirtualSoundDevice &other);

  public:
    explicit VirtualSoundDevice(SoundMixer &inMixer);
    ~VirtualSoundDevice() override;

    /**
    The volume of the source, from 0 to SoundMixer::MAX_VOLUME (the default)
    */
    void setVolume(int inVolume);

    /**
    False when the mixer is closed or the source is not stereo
    */
    bool open(int rate, int channels, int periodFrames, SoundSource *inSource) override;
    void close() override;
    bool isOpen() const override;
    int getSampleRate() const override;
    int getChannels() const override;
    int getFramesPerPeriod() const override;

    void fill(short *samples, int frames) override;

    /**
    As the mixer: it is heard with sounds that start while they are heard
    */
    bool isLive() const override;
};

#endif
