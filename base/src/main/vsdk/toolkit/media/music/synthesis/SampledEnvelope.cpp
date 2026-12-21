#include "vsdk/toolkit/media/music/synthesis/SampledEnvelope.h"

constexpr int SampledEnvelope::LEVELS;
constexpr int SampledEnvelope::HELD_LEVEL;
constexpr int SampledEnvelope::RELEASED_LEVEL;
constexpr double SampledEnvelope::SILENCE;
constexpr double SampledEnvelope::UNHEARD;

namespace
{

/// The decibels of a second of an envelope that is not heard as one
constexpr double AT_ONCE = 60000.0;
/// A release without a click
constexpr double RELEASE_SPEED = 1000.0;

} // namespace

SampledEnvelope::SampledEnvelope(const double *inLevels, const double *inSpeeds, bool inHeld) : held(inHeld)
{
    for (int i = 0; i < LEVELS; i++)
    {
        levels[i] = inLevels[i];
        speeds[i] = inSpeeds[i];
    }
}

SampledEnvelope SampledEnvelope::flat()
{
    const double flatLevels[LEVELS] = {0.0, 0.0, 0.0, SILENCE, SILENCE, SILENCE};
    const double flatSpeeds[LEVELS] = {AT_ONCE, AT_ONCE, AT_ONCE, RELEASE_SPEED, RELEASE_SPEED, RELEASE_SPEED};
    return SampledEnvelope(flatLevels, flatSpeeds, true);
}

SampledEnvelope SampledEnvelope::withHold(bool inHeld) const
{
    return SampledEnvelope(levels, speeds, inHeld);
}
