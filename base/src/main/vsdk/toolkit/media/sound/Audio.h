#ifndef __VSDK_AUDIO__
#define __VSDK_AUDIO__

#include "java/lang/String.h"
#include "vsdk/toolkit/media/MediaEntity.h"

/**
What every digitized sound of the toolkit has, as `Image` is for the images:
a sample rate, a number of channels and a length in frames, a frame being one
sample of each channel. The channels are the tracks of the sound: one for a
mono sound, two for a stereo one (left and right), and as many as needed for
the sounds of several tracks.

- `PcmSound` is the uncompressed one: the samples are in memory, as a wave
  file keeps them, and can be played.
- `AudioCompressed` keeps the bytes of a compressed format (Ogg Vorbis, MP3),
  without access to its samples: an `AudioDecoder` turns it into a `PcmSound`.
*/
class Audio : public MediaEntity
{
  public:
    /**
    Frames per second
    */
    virtual int getSampleRate() const = 0;
    virtual int getChannels() const = 0;
    virtual int getFrameCount() const = 0;

    /**
    The length in seconds, 0 when the sample rate is not known
    */
    double getDuration() const;

    /**
    The channels in words: mono, stereo or their number
    */
    static java::String nameOfChannels(int channels);
};

#endif
