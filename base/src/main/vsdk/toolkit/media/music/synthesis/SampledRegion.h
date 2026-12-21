#ifndef __VSDK_SAMPLED_REGION__
#define __VSDK_SAMPLED_REGION__

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/media/music/synthesis/SampledEnvelope.h"
#include "vsdk/toolkit/media/music/synthesis/SampledOscillation.h"

/**
A recorded sound of a `SampledInstrument` and the keys that play it: its samples (mono, signed, of 16 bits), the pitch
that they have at their sample rate, and how they are played. The pitches are in semitones from the key 0.

The end of a sound with a loop is played again and again while the note is heard, from a frame to another one, which
may be between two samples: so a loop of some waves is in tune. A loop of both ways is played forward and backward in
turns; it is the same as a longer loop of one way, the one of `getLoopLength` and `getPlayedSample`.

C++ port of Java's `vsdk.toolkit.media.music.synthesis.SampledRegion`.
*/
class SampledRegion
{
  private:
    java::ArrayList<short> samples;
    int sampleRate;
    double rootPitch;
    double lowPitch;
    double highPitch;
    double loopStart;
    double loopEnd;
    bool loopedBothWays;
    int scaleKey;
    double scale;
    double balance;
    SampledEnvelope envelope;
    SampledOscillation tremolo;
    SampledOscillation vibrato;

  public:
    // Only used by ArrayList
    SampledRegion();

    /**
    The sound of a pitch, for every key, without a loop, a tremolo nor a vibrato, at both sides and with the flat
    envelope
    */
    SampledRegion(const java::ArrayList<short> &inSamples, int inSampleRate, double inRootPitch);

    const java::ArrayList<short> &getSamples() const;

    int getSampleRate() const;

    double getRootPitch() const;

    double getLowPitch() const;

    double getHighPitch() const;

    /**
    The pitches of the keys that play it
    */
    void setPitches(double low, double high);

    bool hasLoop() const;

    double getLoopStart() const;

    double getLoopEnd() const;

    bool isLoopedBothWays() const;

    /**
    @param start the first frame of the loop, and the parts of one
    @param end the frame after the last one of the loop; the loop of both ways turns there
    */
    void setLoop(double start, double end, bool bothWays);

    /**
    The frames that are played before the loop starts again, 0 without a loop
    */
    double getLoopLength() const;

    /**
    The frame of the samples that is heard at a frame since the start of the note, as if the loops were not there
    */
    int getPlayedFrame(int frame) const;

    /**
    The sample of a frame of `getPlayedFrame`: silence after the end of a sound without a loop
    */
    int getPlayedSample(int frame) const;

    /**
    The key that sounds with its own pitch, whatever the scale is
    */
    int getScaleKey() const;

    /**
    The semitones from a key to the next one: 1 in a musical instrument, and 0 in a percussion that has always the same
    pitch
    */
    double getScale() const;

    void setScale(int key, double semitones);

    /**
    The pitch that a key gives to it
    */
    double pitchOf(int key) const;

    /**
    Where it is heard, from -1 (left) to 1 (right), around the place of its channel
    */
    double getBalance() const;

    void setBalance(double value);

    const SampledEnvelope &getEnvelope() const;

    void setEnvelope(const SampledEnvelope &value);

    const SampledOscillation &getTremolo() const;

    void setTremolo(const SampledOscillation &value);

    const SampledOscillation &getVibrato() const;

    void setVibrato(const SampledOscillation &value);
};

inline const java::ArrayList<short> &SampledRegion::getSamples() const
{
    return samples;
}

inline int SampledRegion::getSampleRate() const
{
    return sampleRate;
}

inline double SampledRegion::getRootPitch() const
{
    return rootPitch;
}

inline double SampledRegion::getLowPitch() const
{
    return lowPitch;
}

inline double SampledRegion::getHighPitch() const
{
    return highPitch;
}

inline bool SampledRegion::hasLoop() const
{
    return loopEnd > loopStart;
}

inline double SampledRegion::getLoopStart() const
{
    return loopStart;
}

inline double SampledRegion::getLoopEnd() const
{
    return loopEnd;
}

inline bool SampledRegion::isLoopedBothWays() const
{
    return loopedBothWays;
}

inline int SampledRegion::getScaleKey() const
{
    return scaleKey;
}

inline double SampledRegion::getScale() const
{
    return scale;
}

inline double SampledRegion::getBalance() const
{
    return balance;
}

inline const SampledEnvelope &SampledRegion::getEnvelope() const
{
    return envelope;
}

inline const SampledOscillation &SampledRegion::getTremolo() const
{
    return tremolo;
}

inline const SampledOscillation &SampledRegion::getVibrato() const
{
    return vibrato;
}

#endif
