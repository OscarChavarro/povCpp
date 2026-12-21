#ifndef __VSDK_PCM_SOUND_CONVERTER__
#define __VSDK_PCM_SOUND_CONVERTER__

class PcmSound;

/**
Converts a `PcmSound` to the format that a `SoundDevice` or a `SoundMixer`
takes: 16 bits, and the sample rate and the channels of the device.

- The bits: a sample of 8 or 16 bits is exact.
- The sample rate: each sample is interpolated between the two nearest ones
  of the sound.
- The channels: a mono sound goes to every channel, a mono device has the
  mean of the channels of the sound, and otherwise each channel goes to its
  own, the ones that the sound does not have being silent.
*/
class PcmSoundConverter
{
  private:
    static constexpr double SAMPLE_RANGE = 32768.0;

    static double channelSample(const PcmSound &sound, int frame, int channel, int deviceChannels);

  public:
    /**
    The sample of 16 bits of a channel of a device with some channels, at a
    frame of the sound that may be between two of them; 0 after the end
    */
    static short sampleAt(const PcmSound &sound, double frame, int channel, int deviceChannels);

    /**
    The whole sound in another format, of 16 bits, owned by the caller; without
    samples when a sample rate is not positive
    */
    static PcmSound *convert(const PcmSound &sound, int sampleRate, int channels);
};

#endif
