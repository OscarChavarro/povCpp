#include "java/io/IOException.h"
#include "vsdk/toolkit/media/sound/AudioCompressed.h"
#include "vsdk/toolkit/media/sound/AudioDecoder.h"

constexpr int AudioCompressed::COMPRESSION_UNKNOWN;
constexpr int AudioCompressed::COMPRESSION_OGG_VORBIS;
constexpr int AudioCompressed::COMPRESSION_MP3;

AudioCompressed::AudioCompressed(const java::ArrayList<unsigned char> &inData)
    : compressionFormat(formatOf(inData)), sampleRate(0), channels(0), frameCount(0), data(inData)
{
}

AudioCompressed::AudioCompressed(int inCompressionFormat, int inSampleRate, int inChannels, int inFrameCount,
                                 const java::ArrayList<unsigned char> &inData)
    : compressionFormat(inCompressionFormat), sampleRate(inSampleRate), channels(inChannels),
      frameCount(inFrameCount), data(inData)
{
}

int AudioCompressed::formatOf(const java::ArrayList<unsigned char> &bytes)
{
    if (startsWith(bytes, "OggS"))
    {
        return COMPRESSION_OGG_VORBIS;
    }
    if (startsWith(bytes, "ID3") || (bytes.size() >= 2 && bytes.get(0) == 0xFF && (bytes.get(1) & 0xE6) == 0xE2))
    {
        return COMPRESSION_MP3;
    }
    return COMPRESSION_UNKNOWN;
}

bool AudioCompressed::startsWith(const java::ArrayList<unsigned char> &bytes, const char *text)
{
    for (int i = 0; text[i] != '\0'; i++)
    {
        if (i >= bytes.size() || bytes.get(i) != static_cast<unsigned char>(text[i]))
        {
            return false;
        }
    }
    return true;
}

int AudioCompressed::getSampleRate() const
{
    return sampleRate;
}

int AudioCompressed::getChannels() const
{
    return channels;
}

int AudioCompressed::getFrameCount() const
{
    return frameCount;
}

int AudioCompressed::getSizeInBytes() const
{
    return static_cast<int>(data.size()) + 4 * INT_SIZE_IN_BYTES + POINTER_SIZE_IN_BYTES;
}

PcmSound *AudioCompressed::decompress(AudioDecoder &decoder) const
{
    if (!decoder.accepts(compressionFormat))
    {
        throw java::IOException(java::String("AudioCompressed: the decoder does not take the format ") +
                                java::String::valueOf(compressionFormat));
    }
    return decoder.decode(*this);
}
