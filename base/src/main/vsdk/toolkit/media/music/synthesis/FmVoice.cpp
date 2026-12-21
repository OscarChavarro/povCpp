#include "vsdk/toolkit/media/music/synthesis/FmVoice.h"

constexpr int FmVoice::LAST_FEEDBACK;

FmVoice::FmVoice() : modulator(), carrier(), feedback(0), additive(false), keyOffset(0)
{
}

FmVoice::FmVoice(const FmOperator &inModulator, const FmOperator &inCarrier, int inFeedback, bool inAdditive,
                 int inKeyOffset)
    : modulator(inModulator), carrier(inCarrier), feedback(inFeedback), additive(inAdditive), keyOffset(inKeyOffset)
{
}
