#ifndef __VSDK_SAMPLED_SYNTHESIZER_VOICE__
#define __VSDK_SAMPLED_SYNTHESIZER_VOICE__

#include "vsdk/toolkit/media/music/synthesis/PlayedVoice.h"
#include "vsdk/toolkit/media/music/synthesis/SampledEnvelopeState.h"

class SampledRegion;

/**
A note of `SampledSynthesizer`, played with one of the regions of its instrument

C++ port of Java's `vsdk.toolkit.media.music.synthesis.SampledSynthesizerVoice`.
C++ port note: the region is not owned, and must live while the note is heard.
*/
class SampledSynthesizerVoice : public PlayedVoice
{
  private:
    const SampledRegion *region;
    SampledEnvelopeState envelope;
    double sampleRate;
    bool active;
    /// Whether the release of the key is heard: a percussion without a loop sounds until its end
    bool endsWithKey;
    double pan;
    bool audible;
    /// The semitones from the pitch of the samples to what sounds, without the bend
    double transposition;
    double bend;
    /// The frame of the region that sounds, and the seconds since the start
    double position;
    double time;
    double loss;
    /// The gain at the end of the last block
    double gain;

    double sampleAt(double place) const;

    double neighbourAt(int frame) const;

  public:
    SampledSynthesizerVoice();

    void setSampleRate(double value);

    /**
    Starts the note, instead of the one that it had
    @param pitch the one of the key, in semitones from the key 0, without the bend
    @param inBend the semitones of the pitch bend of the channel
    @param percussion whether it is a note of the percussion channel
    */
    void start(const SampledRegion &inRegion, double pitch, double inBend, bool percussion);

    void releaseSound() override;

    void silence() override;

    bool isActive() const override;

    void setBend(double value) override;

    void setLoss(double decibels) override;

    void setPlace(int inPan, bool inAudible) override;

    /**
    The place of the channel and of the region, from 0 (left) to 127 (right)
    */
    double getPan() const;

    bool isAudible() const;

    /**
    Adds a block of samples of the note to the ones of both sides
    */
    void addTo(double *leftSide, double *rightSide, int samples, double left, double right);
};

inline bool SampledSynthesizerVoice::isActive() const
{
    return active;
}

inline double SampledSynthesizerVoice::getPan() const
{
    return pan;
}

inline bool SampledSynthesizerVoice::isAudible() const
{
    return audible;
}

#endif
