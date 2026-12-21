#include "java/lang/Math.h"
#include "vsdk/toolkit/media/music/synthesis/FmEnvelope.h"
#include "vsdk/toolkit/media/music/synthesis/FmOperator.h"
#include "vsdk/toolkit/media/music/synthesis/FmSynthesizerOperator.h"

namespace
{

/// The seconds from silence to the maximum, and back, with the lowest rate that moves (4 of 63)
constexpr double ATTACK_SECONDS = 2.826;
constexpr double DECAY_SECONDS = 39.281;
/// The rate, of 63, from which the attack takes no time
constexpr int INSTANT_RATE = 60;
/// The attack approaches the maximum by this many times e
constexpr double ATTACK_SHAPE = 6.24;
/// The attack ends when it is this near to the maximum, in decibels
constexpr double ATTACK_END = 0.1875;
/// The depth of the tremolo, in decibels
constexpr double TREMOLO_DEPTH = 1.0;
/// The vibrato moves the pitch this part of it
constexpr double VIBRATO_DEPTH = 0.004;
/// The frequency from which the level falls with the pitch
constexpr double SCALING_FREQUENCY = 48.55;
/// The times that the logarithmic sawtooth would halve in a whole turn
constexpr double SAWTOOTH_OCTAVES = 32.0;

} // namespace

constexpr double FmSynthesizerOperator::SILENCE;

FmSynthesizerOperator::FmSynthesizerOperator()
    : sampleRate(1.0), stage(FmEnvelopeStage::OFF), attenuation(SILENCE), loss(SILENCE), level(0.0), scaling(0.0),
      sustainLevel(0.0), stays(false), trembles(false), vibrates(false), multiplier(1.0), waveform(FmWaveform::SINE),
      attackRate(0), decayRate(0), releaseRate(0), scalesRates(false), scale(0.0), rateOffset(0), phase(0.0),
      phaseStep(0.0), gain(0.0), gainStep(0.0)
{
}

void FmSynthesizerOperator::start(const FmOperator &source, double inSampleRate, double frequency)
{
    const FmEnvelope &envelope = source.getEnvelope();
    sampleRate = inSampleRate;
    trembles = source.hasTremolo();
    vibrates = source.hasVibrato();
    stays = envelope.isHeld();
    scalesRates = envelope.isScaledByPitch();
    multiplier = source.getFrequencyFactor();
    attackRate = envelope.getAttackRate();
    decayRate = envelope.getDecayRate();
    sustainLevel = envelope.getSustainLevel();
    releaseRate = envelope.getReleaseRate();
    waveform = source.getWaveform();
    scale = source.getLevelScaling();
    setLevel(source.getLevel());
    setFrequency(frequency);
    phase = 0.0;
    gain = 0.0;
    attenuation = SILENCE;
    loss = SILENCE;
    stage = FmEnvelopeStage::ATTACK;
}

void FmSynthesizerOperator::setLevel(double decibels)
{
    level = decibels;
}

void FmSynthesizerOperator::setFrequency(double frequency)
{
    phaseStep = frequency * multiplier / sampleRate;
    const double octaves = java::Math::max(0.0, java::Math::log(frequency / SCALING_FREQUENCY) / java::Math::log(2.0));
    scaling = scale * octaves;
    // The chip adds two rates of 63 for each octave, or one for each two octaves
    const int octave = static_cast<int>(java::Math::floor(java::Math::min(7.0, octaves)));
    rateOffset = scalesRates ? 2 * octave + 1 : octave >> 1;
}

void FmSynthesizerOperator::release()
{
    if (stage != FmEnvelopeStage::OFF)
    {
        stage = FmEnvelopeStage::RELEASE;
    }
}

bool FmSynthesizerOperator::isOff() const
{
    return stage == FmEnvelopeStage::OFF;
}

void FmSynthesizerOperator::startBlock(int samples, double tremolo)
{
    advanceEnvelope(samples / sampleRate);
    const double decibels = attenuation + level + scaling + (trembles ? tremolo * TREMOLO_DEPTH : 0.0);
    const bool silent = stage == FmEnvelopeStage::OFF || decibels >= SILENCE;
    loss = silent ? SILENCE : decibels;
    gainStep = (gainOf(loss) - gain) / samples;
}

double FmSynthesizerOperator::gainOf(double decibels)
{
    return decibels >= SILENCE ? 0.0 : java::Math::pow(10.0, -decibels / 20.0);
}

void FmSynthesizerOperator::advanceEnvelope(double seconds)
{
    switch (stage)
    {
    case FmEnvelopeStage::ATTACK:
        advanceAttack(seconds);
        break;
    case FmEnvelopeStage::DECAY:
        attenuation += SILENCE * speedOf(decayRate, DECAY_SECONDS) * seconds;
        if (attenuation >= sustainLevel)
        {
            attenuation = sustainLevel;
            stage = FmEnvelopeStage::SUSTAIN;
        }
        break;
    case FmEnvelopeStage::SUSTAIN:
        if (stays)
        {
            break;
        }
        fade(seconds);
        break;
    case FmEnvelopeStage::RELEASE:
        fade(seconds);
        break;
    default:
        break;
    }
}

void FmSynthesizerOperator::advanceAttack(double seconds)
{
    if (effectiveRate(attackRate) >= INSTANT_RATE)
    {
        attenuation = 0.0;
    }
    else
    {
        attenuation *= java::Math::exp(-ATTACK_SHAPE * speedOf(attackRate, ATTACK_SECONDS) * seconds);
    }
    if (attenuation < ATTACK_END)
    {
        attenuation = 0.0;
        stage = FmEnvelopeStage::DECAY;
    }
}

void FmSynthesizerOperator::fade(double seconds)
{
    attenuation += SILENCE * speedOf(releaseRate, DECAY_SECONDS) * seconds;
    if (attenuation >= SILENCE)
    {
        attenuation = SILENCE;
        stage = FmEnvelopeStage::OFF;
    }
}

int FmSynthesizerOperator::effectiveRate(int rate) const
{
    return java::Math::min(63, 4 * rate + rateOffset);
}

double FmSynthesizerOperator::speedOf(int rate, double secondsOfTheLowest) const
{
    return rate == 0 ? 0.0 : java::Math::pow(2.0, (effectiveRate(rate) - 4) / 4.0) / secondsOfTheLowest;
}

double FmSynthesizerOperator::nextSample(double modulation, double vibrato)
{
    const double turns = phase + modulation;
    const double sample = waveOf(waveform, turns) * gain;
    phase += vibrates ? phaseStep * (1.0 + vibrato * VIBRATO_DEPTH) : phaseStep;
    if (phase >= 1.0)
    {
        phase -= java::Math::floor(phase);
    }
    gain += gainStep;
    return sample;
}

double FmSynthesizerOperator::waveOf(FmWaveform waveform, double turns)
{
    const double turn = turns - java::Math::floor(turns);
    const double sine = java::Math::sin(2.0 * java::Math::PI * turn);
    switch (waveform)
    {
    case FmWaveform::HALF_SINE:
        return java::Math::max(0.0, sine);
    case FmWaveform::ABSOLUTE_SINE:
        return java::Math::abs(sine);
    case FmWaveform::QUARTER_SINE:
        return turn < 0.25 || (turn >= 0.5 && turn < 0.75) ? java::Math::abs(sine) : 0.0;
    case FmWaveform::DOUBLE_SINE:
        return turn < 0.5 ? java::Math::sin(4.0 * java::Math::PI * turn) : 0.0;
    case FmWaveform::DOUBLE_ABSOLUTE_SINE:
        return turn < 0.5 ? java::Math::abs(java::Math::sin(4.0 * java::Math::PI * turn)) : 0.0;
    case FmWaveform::SQUARE:
        return turn < 0.5 ? 1.0 : -1.0;
    case FmWaveform::LOGARITHMIC_SAWTOOTH:
        return turn < 0.5 ? java::Math::pow(2.0, -SAWTOOTH_OCTAVES * turn)
                          : -java::Math::pow(2.0, -SAWTOOTH_OCTAVES * (1.0 - turn));
    default:
        return sine;
    }
}
