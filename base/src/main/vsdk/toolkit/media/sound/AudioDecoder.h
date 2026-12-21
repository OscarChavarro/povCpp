#ifndef __VSDK_AUDIO_DECODER__
#define __VSDK_AUDIO_DECODER__

class AudioCompressed;
class PcmSound;

/**
A decoder of compressed sounds, which each adapter gives with the library of
its platform (libvorbisfile, the Web Audio API...), so that `base` depends on
none. None is written yet (`doc/audio.md`, section 5).
*/
class AudioDecoder
{
  public:
    virtual ~AudioDecoder();

    /**
    Whether it decodes a format (`AudioCompressed::COMPRESSION_OGG_VORBIS`...)
    */
    virtual bool accepts(int compressionFormat) const = 0;

    /**
    The whole sound, with its samples in memory, owned by the caller. Throws
    java::IOException when the bytes are wrong.
    */
    virtual PcmSound *decode(const AudioCompressed &audio) = 0;
};

#endif
