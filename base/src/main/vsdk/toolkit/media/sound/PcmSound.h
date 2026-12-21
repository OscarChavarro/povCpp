#ifndef __VSDK_PCM_SOUND__
#define __VSDK_PCM_SOUND__

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/media/sound/Audio.h"

/**
A digitized sound in memory, the uncompressed `Audio`, as a wave file (WAV)
keeps it: linear PCM samples at a sample rate, in frames of one sample for
each channel, one after the other. The samples of 8 bits are unsigned (128
is the silence), and the wider ones (16, 24 and 32 bits) are signed and
little endian.

The bytes are as the devices and the files take them (`getData`). Whoever
needs numbers takes the samples from -1 to 1 (`getSample`,
`getChannelSamples`), which do not depend on the bits of a sample. A sound
of several tracks is made of mono ones with `ofChannels`, and
`extractChannel` gives one of them back.
*/
class PcmSound : public Audio
{
  private:
    int sampleRate;
    int channels;
    int bitsPerSample;
    java::ArrayList<unsigned char> data;

    static unsigned char silenceOf(int bits);

  public:
    /**
    data has whole frames: a multiple of channels * bitsPerSample / 8 bytes
    */
    PcmSound(int inSampleRate, int inChannels, int inBitsPerSample, const java::ArrayList<unsigned char> &inData);

    /**
    The sound whose channels are the ones of some sounds, in their order, owned
    by the caller: two mono sounds give a stereo one. They have the same sample
    rate and the same bits per sample, or a java::IllegalArgumentException is
    thrown; the shorter ones are followed by silence.
    */
    static PcmSound *ofChannels(const java::ArrayList<const PcmSound *> &tracks);

    /**
    A sound of 16 bits made of its samples, one for each channel in each
    frame, owned by the caller
    */
    static PcmSound *ofSamples(int sampleRate, int channels, const java::ArrayList<short> &samples);

    /**
    One channel, from 0, as a mono sound, owned by the caller
    */
    PcmSound *extractChannel(int channel) const;

    int getSampleRate() const override;
    int getChannels() const override;
    int getBitsPerSample() const;

    /**
    The bytes of a frame
    */
    int getFrameSize() const;
    int getFrameCount() const override;
    const java::ArrayList<unsigned char> &getData() const;
    int getSizeInBytes() const override;

    /**
    A sample, from -1 to 1: its value over half the range of its bits
    */
    double getSample(int frame, int channel) const;

    /**
    The samples of one channel, from -1 to 1
    */
    java::ArrayList<float> getChannelSamples(int channel) const;

    /**
    The format in words: `11025 Hz, 8 bits, mono`
    */
    java::String describeFormat() const;
};

inline int PcmSound::getBitsPerSample() const
{
    return bitsPerSample;
}

inline int PcmSound::getFrameSize() const
{
    return channels * bitsPerSample / 8;
}

/**
The bytes of the samples
*/
inline const java::ArrayList<unsigned char> &PcmSound::getData() const
{
    return data;
}

#endif
