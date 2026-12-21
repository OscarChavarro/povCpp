#include "vsdk/toolkit/media/music/synthesis/FmEnvelope.h"

FmEnvelope::FmEnvelope()
    : attackRate(0), decayRate(0), sustainLevel(0.0), releaseRate(0), held(false), scaledByPitch(false)
{
}

FmEnvelope::FmEnvelope(int inAttackRate, int inDecayRate, double inSustainLevel, int inReleaseRate, bool inHeld,
                       bool inScaledByPitch)
    : attackRate(inAttackRate), decayRate(inDecayRate), sustainLevel(inSustainLevel), releaseRate(inReleaseRate),
      held(inHeld), scaledByPitch(inScaledByPitch)
{
}
