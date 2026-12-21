#include "java/lang/Math.h"
#include "vsdk/toolkit/media/sound/PcmSound.h"
#include "vsdk/toolkit/media/sound/PcmSoundConverter.h"

constexpr double PcmSoundConverter::SAMPLE_RANGE;

short PcmSoundConverter::sampleAt(const PcmSound &sound, double frame, int channel, int deviceChannels)
{
    const int count = sound.getFrameCount();
    const double whole = java::Math::floor(frame);
    if (whole >= count)
    {
        return 0;
    }
    const int before = static_cast<int>(whole);
    const double part = frame - whole;
    double value = channelSample(sound, before, channel, deviceChannels);
    if (part > 0.0 && before + 1 < count)
    {
        value += part * (channelSample(sound, before + 1, channel, deviceChannels) - value);
    }
    const double rounded = java::Math::floor(value * SAMPLE_RANGE + 0.5);
    return static_cast<short>(
        java::Math::max(-1.0 * SAMPLE_RANGE, java::Math::min(SAMPLE_RANGE - 1.0, rounded)));
}

double PcmSoundConverter::channelSample(const PcmSound &sound, int frame, int channel, int deviceChannels)
{
    const int channels = sound.getChannels();
    if (channels == 1)
    {
        return sound.getSample(frame, 0);
    }
    if (deviceChannels == 1)
    {
        double sum = 0.0;
        for (int i = 0; i < channels; i++)
        {
            sum += sound.getSample(frame, i);
        }
        return sum / channels;
    }
    return channel < channels ? sound.getSample(frame, channel) : 0.0;
}

PcmSound *PcmSoundConverter::convert(const PcmSound &sound, int sampleRate, int channels)
{
    if (sound.getSampleRate() <= 0 || sampleRate <= 0)
    {
        return PcmSound::ofSamples(sampleRate, channels, java::ArrayList<short>());
    }
    const long long frames = static_cast<long long>(sound.getFrameCount()) * sampleRate / sound.getSampleRate();
    const double step = static_cast<double>(sound.getSampleRate()) / sampleRate;
    java::ArrayList<short> samples;
    samples.ensureCapacity(static_cast<long int>(frames) * channels);
    for (long long i = 0; i < frames; i++)
    {
        for (int channel = 0; channel < channels; channel++)
        {
            samples.add(sampleAt(sound, static_cast<double>(i) * step, channel, channels));
        }
    }
    return PcmSound::ofSamples(sampleRate, channels, samples);
}
