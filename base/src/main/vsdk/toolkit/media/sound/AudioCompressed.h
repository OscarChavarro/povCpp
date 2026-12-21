#ifndef __VSDK_AUDIO_COMPRESSED__
#define __VSDK_AUDIO_COMPRESSED__

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/media/sound/Audio.h"

class AudioDecoder;
class PcmSound;

/**
A compressed sound, the counterpart of `RGBAImageCompressed` for the
`Audio`: it keeps the bytes of the file in memory, as they are, and the
format that compresses them. There is no access to its samples; an
`AudioDecoder` of its format gives them, as a `PcmSound` (`decompress`).

The sample rate, the channels and the frames are the ones that whoever makes
it knows: 0 until the headers of the format are read or the sound is decoded.

This class is the place prepared for the compressed formats: no decoder is
written yet (`doc/audio.md`, section 5).
*/
class AudioCompressed : public Audio
{
  public:
    static constexpr int COMPRESSION_UNKNOWN = 0;
    static constexpr int COMPRESSION_OGG_VORBIS = 1;
    static constexpr int COMPRESSION_MP3 = 2;

  private:
    int compressionFormat;
    int sampleRate;
    int channels;
    int frameCount;
    java::ArrayList<unsigned char> data;

    static bool startsWith(const java::ArrayList<unsigned char> &bytes, const char *text);

  public:
    /**
    A sound of which only the bytes are known, of the format that they tell
    (`formatOf`)
    */
    explicit AudioCompressed(const java::ArrayList<unsigned char> &inData);
    AudioCompressed(int inCompressionFormat, int inSampleRate, int inChannels, int inFrameCount,
                    const java::ArrayList<unsigned char> &inData);

    /**
    The format of some bytes, from their first ones: an Ogg page starts with
    `OggS`, and an MP3 file with an `ID3` tag or with the header of a frame
    (11 bits in 1, the synchronism, and the layer III)
    */
    static int formatOf(const java::ArrayList<unsigned char> &bytes);

    int getCompressionFormat() const;
    int getSampleRate() const override;
    int getChannels() const override;
    int getFrameCount() const override;
    const java::ArrayList<unsigned char> &getData() const;
    int getSizeInBytes() const override;

    /**
    The sound with its samples in memory, owned by the caller. Throws
    java::IOException when the decoder does not take this format or the bytes
    are wrong.
    */
    PcmSound *decompress(AudioDecoder &decoder) const;
};

inline int AudioCompressed::getCompressionFormat() const
{
    return compressionFormat;
}

/**
The compressed bytes
*/
inline const java::ArrayList<unsigned char> &AudioCompressed::getData() const
{
    return data;
}

#endif
