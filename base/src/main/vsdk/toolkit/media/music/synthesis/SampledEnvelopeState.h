#ifndef __VSDK_SAMPLED_ENVELOPE_STATE__
#define __VSDK_SAMPLED_ENVELOPE_STATE__

#include "vsdk/toolkit/media/music/synthesis/SampledEnvelope.h"

/**
Where a note is in its `SampledEnvelope`

C++ port of Java's `vsdk.toolkit.media.music.synthesis.SampledEnvelopeState`.
*/
class SampledEnvelopeState
{
  private:
    SampledEnvelope envelope;
    /// The decibels that the note loses, and the level where it goes
    double loss;
    int level;
    bool released;
    bool ended;

  public:
    /**
    Of a note that ended
    */
    SampledEnvelopeState();

    /**
    A note starts, instead of the one that it had
    */
    void start(const SampledEnvelope &inEnvelope);

    /**
    The key is released, once
    */
    void release();

    void advance(double seconds);

    /**
    The decibels that the note loses now, up to SampledEnvelope::SILENCE
    */
    double getLoss() const;

    bool isReleased() const;

    /**
    Whether the note is not heard any more
    */
    bool isEnded() const;
};

inline double SampledEnvelopeState::getLoss() const
{
    return loss;
}

inline bool SampledEnvelopeState::isReleased() const
{
    return released;
}

inline bool SampledEnvelopeState::isEnded() const
{
    return ended;
}

#endif
