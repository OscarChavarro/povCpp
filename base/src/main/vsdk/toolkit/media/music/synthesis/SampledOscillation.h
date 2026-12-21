#ifndef __VSDK_SAMPLED_OSCILLATION__
#define __VSDK_SAMPLED_OSCILLATION__

/**
A slow sine that moves the loudness (tremolo) or the pitch (vibrato) of a `SampledRegion`.

C++ port of Java's `vsdk.toolkit.media.music.synthesis.SampledOscillation`.
*/
class SampledOscillation
{
  private:
    double frequency;
    double depth;
    double sweep;

  public:
    /**
    @param inFrequency in hertz
    @param inDepth how far it goes from the middle: in semitones for a vibrato, and as a part of the loudness for a
    tremolo, which only takes from it
    @param inSweep the seconds from the start of the note until the whole depth
    */
    SampledOscillation(double inFrequency, double inDepth, double inSweep);

    /**
    The one that moves nothing
    */
    static SampledOscillation still();

    bool isStill() const;

    double getFrequency() const;

    double getDepth() const;

    double getSweep() const;

    /**
    The part of the whole depth, from -1 to 1, at a second of the note
    */
    double valueAt(double second) const;
};

inline bool SampledOscillation::isStill() const
{
    return depth == 0.0 || frequency == 0.0;
}

inline double SampledOscillation::getFrequency() const
{
    return frequency;
}

inline double SampledOscillation::getDepth() const
{
    return depth;
}

inline double SampledOscillation::getSweep() const
{
    return sweep;
}

#endif
