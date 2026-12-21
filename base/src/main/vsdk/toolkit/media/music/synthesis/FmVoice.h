#ifndef __VSDK_FM_VOICE__
#define __VSDK_FM_VOICE__

#include "vsdk/toolkit/media/music/synthesis/FmOperator.h"

/**
A voice of an `FmInstrument`: two operators, a modulator that moves the phase of
a carrier, which is the one heard (frequency modulation), or both heard at once

C++ port of Java's `vsdk.toolkit.media.music.synthesis.FmVoice`.
*/
class FmVoice
{
  public:
    /// The strongest feedback
    static constexpr int LAST_FEEDBACK = 7;

  private:
    FmOperator modulator;
    FmOperator carrier;
    int feedback;
    bool additive;
    int keyOffset;

  public:
    // Only used by ArrayList
    FmVoice();

    /**
    @param inFeedback how much the modulator moves its own phase: 0 for nothing, and then twice in each step
    @param inAdditive whether both operators are heard, and the first one does not modulate the second one
    @param inKeyOffset the semitones from the key of the note to the one that sounds
    */
    FmVoice(const FmOperator &inModulator, const FmOperator &inCarrier, int inFeedback, bool inAdditive,
            int inKeyOffset);

    const FmOperator &getModulator() const;

    const FmOperator &getCarrier() const;

    int getFeedback() const;

    bool isAdditive() const;

    int getKeyOffset() const;
};

inline const FmOperator &FmVoice::getModulator() const
{
    return modulator;
}

inline const FmOperator &FmVoice::getCarrier() const
{
    return carrier;
}

inline int FmVoice::getFeedback() const
{
    return feedback;
}

inline bool FmVoice::isAdditive() const
{
    return additive;
}

inline int FmVoice::getKeyOffset() const
{
    return keyOffset;
}

#endif
