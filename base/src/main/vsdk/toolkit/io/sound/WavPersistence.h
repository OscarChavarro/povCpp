#ifndef __VSDK_WAV_PERSISTENCE__
#define __VSDK_WAV_PERSISTENCE__

#include "java/util/ArrayList.txx"

class PcmSound;
class PersistenceElement;

/**
Reads and writes the wave files (WAV) of linear PCM samples: a RIFF file of
form WAVE, with a `fmt ` chunk (the format, 1 for PCM, the channels, the
sample rate, the bytes per second, the bytes of a frame and the bits of a
sample) and a `data` chunk with the samples. Every number is little endian,
and a chunk of an odd size is followed by a byte of padding.

The reader reads the fields one by one inside a label named wave, each chunk
inside a label named chunk, and skips the chunks it does not know (`LIST`,
`fact`...), the bytes of a `fmt ` chunk after its 16 bytes, and the bytes
after the RIFF file.
*/
class WavPersistence
{
  public:
    static constexpr int PCM = 1;
    /// The bytes of a `fmt ` chunk of PCM
    static constexpr int FORMAT_SIZE = 16;
    /// The bytes of the RIFF header, and of the header of a chunk
    static constexpr int RIFF_HEADER_SIZE = 12;
    static constexpr int CHUNK_HEADER_SIZE = 8;

  private:
    /**
    The fields of a `fmt ` chunk
    */
    struct WavFormat
    {
        int code;
        int channels;
        int sampleRate;
        int byteRate;
        int blockAlign;
        int bitsPerSample;
    };

    static void writeTag(PersistenceElement &out, const char *tag);
    static PcmSound *importFields(PersistenceElement &in, int length);
    static WavFormat importFormat(PersistenceElement &in, long long chunkSize);
    static void importSamples(PersistenceElement &in, int count, java::ArrayList<unsigned char> &samples);
    static void skipTheRest(PersistenceElement &in, long long count);

    /**
    Throws java::IOException when the status of an operation is not
    PERSISTENCE_OK
    */
    static void check(int status);

  public:
    /**
    Writes the sound as a wave file of PCM samples. Throws java::IOException
    when it can not be written.
    */
    static void exportWav(PersistenceElement &out, const PcmSound &sound);

    /**
    The sound of the next length bytes, owned by the caller, or null when its
    samples are not linear PCM. Throws java::IOException when they are not a
    RIFF file of form WAVE, a chunk goes past their end, or they have no
    `fmt ` or no `data` chunk.
    */
    static PcmSound *importWav(PersistenceElement &in, int length);
};

#endif
