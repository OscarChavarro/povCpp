#ifndef __VSDK_FM_SYNTHESIZER_OPERATOR__
#define __VSDK_FM_SYNTHESIZER_OPERATOR__

#include "vsdk/toolkit/media/music/synthesis/FmEnvelopeStage.h"
#include "vsdk/toolkit/media/music/synthesis/FmWaveform.h"

class FmOperator;

/**
An operator of a note that plays, with the data of an `FmOperator`: a wave whose
phase another one may move, under an envelope in decibels, with the times of the
chips of the OPL family.

The envelope changes once in each block of samples, and goes smoothly from one
block to the next.

C++ port of Java's `vsdk.toolkit.media.music.synthesis.FmSynthesizerOperator`.
*/
class FmSynthesizerOperator
{
  public:
    /// The attenuation that is not heard, in decibels
    static constexpr double SILENCE = 96.0;

  private:
    double sampleRate;
    FmEnvelopeStage stage;
    double attenuation;
    /// The decibels under the maximum in the block, with the ones of the level and of the pitch
    double loss;
    /// The decibels of the level of the operator and of the pitch
    double level;
    double scaling;
    double sustainLevel;
    bool stays;
    bool trembles;
    bool vibrates;
    double multiplier;
    FmWaveform waveform;
    int attackRate;
    int decayRate;
    int releaseRate;
    bool scalesRates;
    double scale;
    /// The rate added by the pitch, of 63
    int rateOffset;
    /// The phase, in turns, and what it grows in each sample
    double phase;
    double phaseStep;
    /// The gain, and what it grows in each sample of the block
    double gain;
    double gainStep;

    void advanceEnvelope(double seconds);

    void advanceAttack(double seconds);

    void fade(double seconds);

    int effectiveRate(int rate) const;

    /**
    The part of the whole way that a rate goes in a second: twice for each four
    rates; nothing for the rate 0
    */
    double speedOf(int rate, double secondsOfTheLowest) const;

  public:
    FmSynthesizerOperator();

    /**
    Starts a note
    */
    void start(const FmOperator &source, double inSampleRate, double frequency);

    /**
    The decibels under the maximum, without the ones of the envelope
    */
    void setLevel(double decibels);

    double getLevel() const;

    /**
    The frequency of the voice, before the multiplier
    */
    void setFrequency(double frequency);

    /**
    The key is released
    */
    void release();

    bool isOff() const;

    /**
    The envelope and the gain of the next block of samples
    @param tremolo from 0 to 1, the moment of the tremolo of all the voices
    */
    void startBlock(int samples, double tremolo);

    /**
    The decibels under the maximum of the last block that was started, up to
    SILENCE
    */
    double getLoss() const;

    /**
    The part of the maximum that some decibels under it leave
    */
    static double gainOf(double decibels);

    /**
    A wave at a moment, from -1 to 1
    @param turns the periods from its start
    */
    static double waveOf(FmWaveform waveform, double turns);

    /**
    The next sample, from -1 to 1
    @param modulation what another wave adds to the phase, in turns
    @param vibrato from -1 to 1, the moment of the vibrato of all the voices
    */
    double nextSample(double modulation, double vibrato);
};

inline double FmSynthesizerOperator::getLevel() const
{
    return level;
}

inline double FmSynthesizerOperator::getLoss() const
{
    return loss;
}

#endif
