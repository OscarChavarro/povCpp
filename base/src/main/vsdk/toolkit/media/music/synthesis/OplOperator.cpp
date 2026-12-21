#include "java/lang/Math.h"
#include "vsdk/toolkit/media/music/synthesis/FmEnvelopeStage.h"
#include "vsdk/toolkit/media/music/synthesis/OplOperator.h"
#include "vsdk/toolkit/media/music/synthesis/OplWaveTable.h"

namespace
{

/// The attenuation of the silence
constexpr int SILENCE = 511;
/// From here an envelope that falls ends
constexpr int NEARLY_SILENCE = 504;
constexpr int LAST_RATE = 63;
/// The rates (without their 2 low bits) that go with every sample, and the one whose attack takes no time
constexpr int FIRST_FAST_RATE = 12;
constexpr int INSTANT_RATE = 15;
/// The bits of the phase under its step
constexpr int PHASE_FRACTION = 9;
constexpr int PHASE_MASK = (OplWaveTable::PERIOD << PHASE_FRACTION) - 1;
/// Twice the times of the frequency for each value of their bits
const int FACTORS[] = {1, 2, 4, 6, 8, 10, 12, 14, 16, 18, 20, 20, 24, 24, 30, 30};
/// Which ones of 8 ticks move the envelope, for the 2 low bits of a slow rate
const int TICKS_THAT_MOVE[] = {0xAA, 0xBA, 0xEE, 0xFE};
/// Which ones of 4 ticks move it twice, for the 2 low bits of a fast rate
const int TICKS_THAT_DOUBLE[] = {0x0, 0x1, 0x5, 0x7};

} // namespace

OplOperator::OplOperator()
    : trembles(false), vibrates(false), held(false), scaledByPitch(false), factor(0), levelScaling(0), level(0),
      attackRate(0), decayRate(0), sustainLevel(0), releaseRate(0), waveform(0), frequency(0), block(0), rateOffset(0),
      pitchLoss(0), stage(FmEnvelopeStage::OFF), attenuation(0), pressed(false), starting(false), phase(0), sample(0),
      sampleBefore(0)
{
    reset();
}

void OplOperator::reset()
{
    writeFlags(0);
    writeLevels(0);
    writeAttackAndDecay(0);
    writeSustainAndRelease(0);
    waveform = 0;
    setPitch(0, 0, 0, 0);
    stage = FmEnvelopeStage::OFF;
    attenuation = SILENCE;
    pressed = false;
    starting = false;
    phase = 0;
    sample = 0;
    sampleBefore = 0;
}

void OplOperator::writeFlags(int value)
{
    trembles = (value & 0x80) != 0;
    vibrates = (value & 0x40) != 0;
    held = (value & 0x20) != 0;
    scaledByPitch = (value & 0x10) != 0;
    factor = FACTORS[value & 0x0F];
}

void OplOperator::writeLevels(int value)
{
    levelScaling = (value >> 6) & 0x03;
    level = value & 0x3F;
}

void OplOperator::writeAttackAndDecay(int value)
{
    attackRate = (value >> 4) & 0x0F;
    decayRate = value & 0x0F;
}

void OplOperator::writeSustainAndRelease(int value)
{
    const int steps = (value >> 4) & 0x0F;
    sustainLevel = steps == 0x0F ? 0x1F : steps;
    releaseRate = value & 0x0F;
}

void OplOperator::writeWaveform(int value)
{
    waveform = value;
}

void OplOperator::setPitch(int inFrequency, int inBlock, int inRateOffset, int inPitchLoss)
{
    frequency = inFrequency;
    block = inBlock;
    rateOffset = inRateOffset;
    pitchLoss = inPitchLoss;
}

void OplOperator::press()
{
    starting = starting || !pressed;
    pressed = true;
}

void OplOperator::release()
{
    pressed = false;
    starting = false;
}

bool OplOperator::isOff() const
{
    return stage == FmEnvelopeStage::OFF && !starting;
}

int OplOperator::getFeedback(int strength) const
{
    return strength == 0 ? 0 : (sample + sampleBefore) >> (9 - strength);
}

void OplOperator::advance(int modulation, int clock, int tremolo, int vibratoStep, bool deepVibrato)
{
    sampleBefore = sample;
    const int loss = java::Math::min(SILENCE, attenuation + (level << 2) + scalingLoss() + (trembles ? tremolo : 0));
    sample = OplWaveTable::sampleOf(waveform, (phase >> PHASE_FRACTION) + modulation, loss);
    if (starting)
    {
        phase = 0;
    }
    advanceEnvelope(clock);
    phase = (phase + phaseStep(vibratoStep, deepVibrato)) & PHASE_MASK;
}

int OplOperator::scalingLoss() const
{
    switch (levelScaling)
    {
    case 1:
        return pitchLoss >> 1;
    case 2:
        return pitchLoss >> 2;
    case 3:
        return pitchLoss;
    default:
        return 0;
    }
}

int OplOperator::phaseStep(int vibratoStep, bool deepVibrato) const
{
    int moved = frequency;
    if (vibrates)
    {
        // A wave of 8 steps: 0, 1/2, 1, 1/2, 0, -1/2, -1, -1/2 of the 3 high bits of the frequency
        int range = (vibratoStep & 3) == 0 ? 0 : (frequency >> 7) >> (vibratoStep & 1);
        range = deepVibrato ? range : range >> 1;
        moved += vibratoStep < 4 ? range : -range;
    }
    return (((moved << block) >> 1) * factor) >> 1;
}

void OplOperator::advanceEnvelope(int clock)
{
    if (starting)
    {
        // It starts from where the note before left it
        attenuation = rateOf(attackRate) >> 2 == INSTANT_RATE ? 0 : attenuation;
        stage = FmEnvelopeStage::ATTACK;
        starting = false;
        return;
    }
    switch (stage)
    {
    case FmEnvelopeStage::ATTACK:
        if (attenuation == 0)
        {
            stage = FmEnvelopeStage::DECAY;
        }
        else if (pressed && rateOf(attackRate) >> 2 != INSTANT_RATE)
        {
            // It approaches the maximum by a part of what is left
            attenuation += (~attenuation * stepOf(attackRate, clock)) >> 3;
        }
        break;
    case FmEnvelopeStage::DECAY:
        if (attenuation >> 4 == sustainLevel)
        {
            stage = FmEnvelopeStage::SUSTAIN;
        }
        else
        {
            fall(decayRate, clock);
        }
        break;
    case FmEnvelopeStage::SUSTAIN:
        if (!held)
        {
            fall(releaseRate, clock);
        }
        break;
    case FmEnvelopeStage::RELEASE:
        fall(releaseRate, clock);
        break;
    default:
        break;
    }
    if (!pressed && stage != FmEnvelopeStage::OFF)
    {
        stage = FmEnvelopeStage::RELEASE;
    }
}

void OplOperator::fall(int rate, int clock)
{
    if (attenuation < NEARLY_SILENCE)
    {
        attenuation += stepOf(rate, clock);
        return;
    }
    attenuation = SILENCE;
    if (stage == FmEnvelopeStage::RELEASE)
    {
        stage = FmEnvelopeStage::OFF;
    }
}

int OplOperator::rateOf(int rate) const
{
    return java::Math::min(LAST_RATE, 4 * rate + (scaledByPitch ? rateOffset : rateOffset >> 2));
}

int OplOperator::stepOf(int rate, int clock) const
{
    if (rate == 0)
    {
        return 0;
    }
    const int whole = rateOf(rate);
    const int speed = whole >> 2;
    const int part = whole & 3;
    // The chip uses in each tick what it computed in the one before
    const int tick = (clock >> 1) - 1;
    const bool ticks = (clock & 1) != 0;
    if (speed < FIRST_FAST_RATE)
    {
        const int wait = FIRST_FAST_RATE - 1 - speed;
        return ticks && (tick & ((1 << wait) - 1)) == 0 ? (TICKS_THAT_MOVE[part] >> ((tick >> wait) & 7)) & 1 : 0;
    }
    const int twice = (TICKS_THAT_DOUBLE[part] >> (tick & 3)) & 1;
    if (speed == FIRST_FAST_RATE)
    {
        return twice == 1 || ticks ? 1 : 0;
    }
    return java::Math::min(4, 1 << (speed - FIRST_FAST_RATE - 1 + twice));
}
