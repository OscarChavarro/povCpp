#include "java/lang/Math.h"
#include "vsdk/toolkit/media/music/synthesis/SampledEnvelopeState.h"

SampledEnvelopeState::SampledEnvelopeState()
    : envelope(SampledEnvelope::flat()), loss(SampledEnvelope::SILENCE), level(0), released(false), ended(true)
{
}

void SampledEnvelopeState::start(const SampledEnvelope &inEnvelope)
{
    envelope = inEnvelope;
    loss = SampledEnvelope::SILENCE;
    level = 0;
    released = false;
    ended = false;
}

void SampledEnvelopeState::release()
{
    if (!released)
    {
        released = true;
        level = java::Math::max(level, static_cast<int>(SampledEnvelope::RELEASED_LEVEL));
    }
}

void SampledEnvelopeState::advance(double seconds)
{
    double left = seconds;
    while (level < SampledEnvelope::LEVELS && left > 0.0)
    {
        if (envelope.isHeld() && !released && level > SampledEnvelope::HELD_LEVEL)
        {
            return;
        }
        const double way = envelope.getLevel(level) - loss;
        const double reach = envelope.getSpeed(level) * left;
        if (java::Math::abs(way) > reach)
        {
            loss += way > 0.0 ? reach : -reach;
            // A release that does not move would never end
            ended = ended || (released && reach == 0.0);
            return;
        }
        left -= way == 0.0 ? 0.0 : java::Math::abs(way) / envelope.getSpeed(level);
        loss = envelope.getLevel(level);
        level++;
    }
    if (level >= SampledEnvelope::LEVELS && (released || loss >= SampledEnvelope::UNHEARD))
    {
        ended = true;
    }
}
