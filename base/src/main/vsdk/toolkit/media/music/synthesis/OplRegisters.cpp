#include "java/lang/Math.h"
#include "vsdk/toolkit/media/music/synthesis/FmEnvelope.h"
#include "vsdk/toolkit/media/music/synthesis/FmOperator.h"
#include "vsdk/toolkit/media/music/synthesis/FmVoice.h"
#include "vsdk/toolkit/media/music/synthesis/FmWaveform.h"
#include "vsdk/toolkit/media/music/synthesis/OplRegisters.h"

namespace
{

// The bits of the register 0x20
constexpr int TREMOLO = 0x80;
constexpr int VIBRATO = 0x40;
constexpr int HELD = 0x20;
constexpr int SCALED_BY_PITCH = 0x10;
// The bit of the register 0xC0
constexpr int ADDITIVE = 0x01;
/// The decibels of a step of the level and of the sustain level
constexpr double LEVEL_STEP = 0.75;
constexpr double SUSTAIN_STEP = 3.0;
/// The last sustain level is much lower than the one before
constexpr double LAST_SUSTAIN = 93.0;
// The decibels lost in each octave, and the times of the frequency, for each value of their bits
const double SCALINGS[] = {0.0, 3.0, 1.5, 6.0};
const double FACTORS[] = {0.5, 1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0, 8.0, 9.0, 10.0, 10.0, 12.0, 12.0, 15.0, 15.0};
const FmWaveform WAVEFORMS[] = {FmWaveform::SINE, FmWaveform::HALF_SINE, FmWaveform::ABSOLUTE_SINE,
                                FmWaveform::QUARTER_SINE, FmWaveform::DOUBLE_SINE, FmWaveform::DOUBLE_ABSOLUTE_SINE,
                                FmWaveform::SQUARE, FmWaveform::LOGARITHMIC_SAWTOOTH};
constexpr int WAVEFORM_COUNT = 8;

} // namespace

FmOperator OplRegisters::operatorOf(int flags, int levels, int attackAndDecay, int sustainAndRelease, int waveform)
{
    const int sustain = (sustainAndRelease >> 4) & 0x0F;
    const FmEnvelope envelope((attackAndDecay >> 4) & 0x0F, attackAndDecay & 0x0F,
                              sustain == 0x0F ? LAST_SUSTAIN : sustain * SUSTAIN_STEP, sustainAndRelease & 0x0F,
                              (flags & HELD) != 0, (flags & SCALED_BY_PITCH) != 0);
    return FmOperator(envelope, WAVEFORMS[waveform & 0x07], FACTORS[flags & 0x0F], (levels & 0x3F) * LEVEL_STEP,
                      SCALINGS[(levels >> 6) & 0x03], (flags & TREMOLO) != 0, (flags & VIBRATO) != 0);
}

FmVoice OplRegisters::voiceOf(const FmOperator &modulator, const FmOperator &carrier, int connection, int keyOffset)
{
    return FmVoice(modulator, carrier, (connection >> 1) & 0x07, (connection & ADDITIVE) != 0, keyOffset);
}

int OplRegisters::flagsOf(const FmOperator &source)
{
    const FmEnvelope &envelope = source.getEnvelope();
    return (source.hasTremolo() ? TREMOLO : 0) | (source.hasVibrato() ? VIBRATO : 0) | (envelope.isHeld() ? HELD : 0) |
           (envelope.isScaledByPitch() ? SCALED_BY_PITCH : 0) | indexOf(FACTORS, 16, source.getFrequencyFactor());
}

int OplRegisters::levelsOf(const FmOperator &source)
{
    const int level = static_cast<int>(java::Math::round(source.getLevel() / LEVEL_STEP));
    return (indexOf(SCALINGS, 4, source.getLevelScaling()) << 6) | java::Math::min(0x3F, level);
}

int OplRegisters::attackAndDecayOf(const FmOperator &source)
{
    return (source.getEnvelope().getAttackRate() << 4) | source.getEnvelope().getDecayRate();
}

int OplRegisters::sustainAndReleaseOf(const FmOperator &source)
{
    const int sustain = static_cast<int>(java::Math::round(source.getEnvelope().getSustainLevel() / SUSTAIN_STEP));
    return (java::Math::min(0x0F, sustain) << 4) | source.getEnvelope().getReleaseRate();
}

int OplRegisters::waveformOf(const FmOperator &source)
{
    int index = 0;
    for (int i = 0; i < WAVEFORM_COUNT; i++)
    {
        if (WAVEFORMS[i] == source.getWaveform())
        {
            index = i;
        }
    }
    return index;
}

int OplRegisters::connectionOf(const FmVoice &voice)
{
    return (voice.getFeedback() << 1) | (voice.isAdditive() ? ADDITIVE : 0);
}

int OplRegisters::indexOf(const double *table, int length, double value)
{
    int nearest = 0;
    for (int i = 1; i < length; i++)
    {
        if (java::Math::abs(table[i] - value) < java::Math::abs(table[nearest] - value))
        {
            nearest = i;
        }
    }
    return nearest;
}
