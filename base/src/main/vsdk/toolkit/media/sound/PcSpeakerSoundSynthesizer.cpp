#include "vsdk/toolkit/media/sound/PcSpeakerSoundSynthesizer.h"
#include "vsdk/toolkit/media/sound/PcmSound.h"

constexpr int PcSpeakerSoundSynthesizer::TIMER_FREQUENCY;
constexpr int PcSpeakerSoundSynthesizer::SQUARE_WAVE_AMPLITUDE;
constexpr int PcSpeakerSoundSynthesizer::TONE_MILLISECONDS;
constexpr int PcSpeakerSoundSynthesizer::BITS_PER_SAMPLE;
constexpr int PcSpeakerSoundSynthesizer::TONE_COUNT;

const int PcSpeakerSoundSynthesizer::DIVISORS[PcSpeakerSoundSynthesizer::TONE_COUNT] = {
    0, 6818, 6628, 6449, 6279, 6087, 5906, 5736, 5575, 5423, 5279, 5120, 4971, 4830, 4697, 4554,
    4435, 4307, 4186, 4058, 3950, 3836, 3728, 3615, 3519, 3418, 3323, 3224, 3131, 3043, 2960, 2875,
    2794, 2711, 2633, 2560, 2485, 2415, 2348, 2281, 2213, 2153, 2089, 2032, 1975, 1918, 1864, 1810,
    1757, 1709, 1659, 1612, 1565, 1521, 1478, 1435, 1395, 1355, 1316, 1280, 1242, 1207, 1173, 1140,
    1107, 1075, 1045, 1015, 986, 959, 931, 905, 879, 854, 829, 806, 783, 760, 739, 718,
    697, 677, 658, 640, 621, 604, 586, 570, 553, 538, 522, 507, 493, 479, 465, 452,
    439, 427, 415, 403, 391, 380, 369, 359, 348, 339, 329, 319, 310, 302, 293, 285,
    276, 269, 261, 253, 246, 239, 232, 226, 219, 213, 207, 201, 195, 190, 184, 179
};

int PcSpeakerSoundSynthesizer::getToneCount()
{
    return TONE_COUNT;
}

int PcSpeakerSoundSynthesizer::frequencyOf(int tone)
{
    if (tone < 0 || tone >= TONE_COUNT || DIVISORS[tone] == 0)
    {
        return 0;
    }
    return TIMER_FREQUENCY / DIVISORS[tone];
}

int PcSpeakerSoundSynthesizer::samplesPerTone(int sampleRate)
{
    return (TONE_MILLISECONDS * sampleRate) / 1000;
}

int PcSpeakerSoundSynthesizer::squareWaveAt(long long phaseOffset, int frequency, int sampleRate)
{
    if (frequency == 0)
    {
        return 0;
    }
    return (phaseOffset * frequency * 2) / sampleRate % 2 == 0 ? SQUARE_WAVE_AMPLITUDE : -SQUARE_WAVE_AMPLITUDE;
}

PcmSound *PcSpeakerSoundSynthesizer::toPcmSound(const PcSpeakerSound &sound, int sampleRate)
{
    const int perTone = samplesPerTone(sampleRate);
    java::ArrayList<short> samples;
    int currentFrequency = 0;
    long long phaseOffset = 0;
    for (int i = 0; i < sound.getLength(); i++)
    {
        const int frequency = frequencyOf(sound.getTone(i));
        if (frequency != currentFrequency)
        {
            currentFrequency = frequency;
            phaseOffset = 0;
        }
        for (int j = 0; j < perTone; j++)
        {
            samples.add(static_cast<short>(squareWaveAt(phaseOffset, currentFrequency, sampleRate)));
            phaseOffset++;
        }
    }
    return PcmSound::ofSamples(sampleRate, 1, samples);
}
