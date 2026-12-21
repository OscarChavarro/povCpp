#ifndef __VSDK_SAMPLED_REGION_TEXT__
#define __VSDK_SAMPLED_REGION_TEXT__

#include "java/lang/String.h"

class SampledOscillation;

/**
Says in words what the numbers of a `SampledRegion` are

C++ port of Java's `vsdk.toolkit.media.music.synthesis.SampledRegionText`.
*/
class SampledRegionText
{
  private:
    SampledRegionText();

  public:
    /**
    A number with some decimals, as 0.05
    */
    static java::String describeNumber(double value, int decimals);

    /**
    A time in milliseconds, or in seconds when it is longer than one
    */
    static java::String describeTime(double seconds);

    /**
    The hertz of a pitch in semitones from the key 0
    */
    static java::String describeFrequency(double pitch);

    /**
    The nearest note to a pitch, and the cents from it when they are not zero
    */
    static java::String describePitch(double pitch);

    /**
    A loudness, from the decibels that are lost
    */
    static java::String describeLoss(double loss);

    /**
    @param balance from -1 (left) to 1 (right)
    */
    static java::String describeBalance(double balance);

    /**
    @param scale the semitones from a key to the next one
    */
    static java::String describeScale(double scale);

    /**
    @param vibrato false for a tremolo
    */
    static java::String describeOscillation(const SampledOscillation &oscillation, bool vibrato);
};

#endif
