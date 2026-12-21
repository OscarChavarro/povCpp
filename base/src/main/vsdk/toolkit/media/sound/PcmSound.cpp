#include "java/lang/IllegalArgumentException.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/media/sound/PcmSound.h"

PcmSound::PcmSound(int inSampleRate, int inChannels, int inBitsPerSample,
                   const java::ArrayList<unsigned char> &inData)
    : sampleRate(inSampleRate), channels(inChannels), bitsPerSample(inBitsPerSample), data(inData)
{
}

unsigned char PcmSound::silenceOf(int bits)
{
    return bits <= 8 ? 128 : 0;
}

PcmSound *PcmSound::ofChannels(const java::ArrayList<const PcmSound *> &tracks)
{
    if (tracks.size() == 0)
    {
        throw java::IllegalArgumentException("PcmSound: no tracks");
    }
    const int rate = tracks.get(0)->getSampleRate();
    const int bits = tracks.get(0)->getBitsPerSample();
    int count = 0;
    int frames = 0;
    for (long int i = 0; i < tracks.size(); i++)
    {
        const PcmSound *track = tracks.get(i);
        if (track->getSampleRate() != rate || track->getBitsPerSample() != bits)
        {
            throw java::IllegalArgumentException("PcmSound: the tracks have different formats");
        }
        count += track->getChannels();
        frames = java::Math::max(frames, track->getFrameCount());
    }
    java::ArrayList<unsigned char> bytes;
    for (int i = 0; i < frames; i++)
    {
        for (long int k = 0; k < tracks.size(); k++)
        {
            const PcmSound *track = tracks.get(k);
            const int size = track->getFrameSize();
            for (int j = 0; j < size; j++)
            {
                bytes.add(i < track->getFrameCount() ? track->data.get(i * size + j) : silenceOf(bits));
            }
        }
    }
    return new PcmSound(rate, count, bits, bytes);
}

PcmSound *PcmSound::ofSamples(int sampleRate, int channels, const java::ArrayList<short> &samples)
{
    java::ArrayList<unsigned char> bytes;
    bytes.ensureCapacity(2 * samples.size());
    for (long int i = 0; i < samples.size(); i++)
    {
        const int value = samples.get(i);
        bytes.add(static_cast<unsigned char>(value & 0xFF));
        bytes.add(static_cast<unsigned char>((value >> 8) & 0xFF));
    }
    return new PcmSound(sampleRate, channels, 16, bytes);
}

PcmSound *PcmSound::extractChannel(int channel) const
{
    const int width = bitsPerSample / 8;
    const int frames = getFrameCount();
    java::ArrayList<unsigned char> bytes;
    for (int i = 0; i < frames; i++)
    {
        for (int j = 0; j < width; j++)
        {
            bytes.add(data.get(i * getFrameSize() + channel * width + j));
        }
    }
    return new PcmSound(sampleRate, 1, bitsPerSample, bytes);
}

int PcmSound::getSampleRate() const
{
    return sampleRate;
}

int PcmSound::getChannels() const
{
    return channels;
}

int PcmSound::getFrameCount() const
{
    const int frameSize = getFrameSize();
    return frameSize > 0 ? static_cast<int>(data.size()) / frameSize : 0;
}

int PcmSound::getSizeInBytes() const
{
    return static_cast<int>(data.size()) + 3 * INT_SIZE_IN_BYTES + POINTER_SIZE_IN_BYTES;
}

double PcmSound::getSample(int frame, int channel) const
{
    const int width = bitsPerSample / 8;
    const int at = frame * getFrameSize() + channel * width;
    if (width == 1)
    {
        return (data.get(at) - 128) / 128.0;
    }
    long long value = static_cast<signed char>(data.get(at + width - 1));
    double halfRange = 128.0;
    for (int i = width - 2; i >= 0; i--)
    {
        value = value * 256 + data.get(at + i);
        halfRange *= 256.0;
    }
    return static_cast<double>(value) / halfRange;
}

java::ArrayList<float> PcmSound::getChannelSamples(int channel) const
{
    java::ArrayList<float> samples;
    const int frames = getFrameCount();
    for (int i = 0; i < frames; i++)
    {
        samples.add(static_cast<float>(getSample(i, channel)));
    }
    return samples;
}

java::String PcmSound::describeFormat() const
{
    return java::String::valueOf(sampleRate) + " Hz, " + java::String::valueOf(bitsPerSample) + " bits, " +
           nameOfChannels(channels);
}
