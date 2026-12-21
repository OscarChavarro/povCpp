#ifndef __VSDK_OPL_OPERATOR__
#define __VSDK_OPL_OPERATOR__

#include "vsdk/toolkit/media/music/synthesis/FmEnvelopeStage.h"

/**
One of the operators of an `OplChip`: its registers, the phase of its wave and its envelope, which advance one sample at
a time with the numbers of the chip.

The envelope is an attenuation of 9 bits, in steps of 0.1875 dB. A rate has 6 bits: the 4 ones of the register and the 2
low ones that only the pitch gives. Each 4 rates go twice as fast.

C++ port of Java's `vsdk.toolkit.media.music.synthesis.OplOperator`.
*/
class OplOperator
{
  private:
    // The registers
    bool trembles;
    bool vibrates;
    bool held;
    bool scaledByPitch;
    int factor;
    int levelScaling;
    int level;
    int attackRate;
    int decayRate;
    int sustainLevel;
    int releaseRate;
    int waveform;
    // What the pitch of its channel gives
    int frequency;
    int block;
    int rateOffset;
    int pitchLoss;
    FmEnvelopeStage stage;
    int attenuation;
    bool pressed;
    /// The key was pressed again, and the next sample starts the note
    bool starting;
    int phase;
    int sample;
    int sampleBefore;

    int scalingLoss() const;

    int phaseStep(int vibratoStep, bool deepVibrato) const;

    //= The envelope ===========================================================
    void advanceEnvelope(int clock);

    void fall(int rate, int clock);

    int rateOf(int rate) const;

    /**
    What a rate moves the envelope in this sample: the slow ones move it one step in some ticks of the clock of the
    envelopes, which goes once each two samples, and the fast ones up to 4 steps in every sample
    */
    int stepOf(int rate, int clock) const;

  public:
    OplOperator();

    void reset();

    void writeFlags(int value);

    void writeLevels(int value);

    void writeAttackAndDecay(int value);

    void writeSustainAndRelease(int value);

    void writeWaveform(int value);

    /**
    @param inFrequency the 10 bits of the channel
    @param inBlock its octave
    @param inRateOffset what it adds to the rates scaled by the pitch, of 63
    @param inPitchLoss the attenuation of 6 dB for each octave
    */
    void setPitch(int inFrequency, int inBlock, int inRateOffset, int inPitchLoss);

    /**
    The chip sees the keys when it makes a sample, so a program has to wait for one between a release and the next
    press; here it does not
    */
    void press();

    void release();

    bool isOff() const;

    int getSample() const;

    /**
    What the last two samples move the phase of the next one, in steps
    */
    int getFeedback(int strength) const;

    /**
    Makes the next sample
    @param modulation what is added to the phase, in steps
    @param clock the samples of the chip before this one
    @param tremolo the attenuation of the tremolo now
    @param vibratoStep the moment of the vibrato, from 0 to 7
    @param deepVibrato 14 cents instead of 7
    */
    void advance(int modulation, int clock, int tremolo, int vibratoStep, bool deepVibrato);
};

inline int OplOperator::getSample() const
{
    return sample;
}

#endif
