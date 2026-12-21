#include "java/lang/Math.h"
#include "vsdk/toolkit/media/music/synthesis/SampledEnvelope.h"
#include "vsdk/toolkit/media/music/synthesis/SampledEnvelopeCurve.h"
#include "vsdk/toolkit/media/music/synthesis/SampledEnvelopeState.h"

SampledEnvelopeCurve::SampledEnvelopeCurve(const SampledEnvelope &envelope, double pressed, double released,
                                           bool endsWithKey, int points)
{
    SampledEnvelopeState state;
    state.start(envelope);
    double second = 0.0;
    for (int i = 0; i < points; i++)
    {
        const double next = (pressed + released) * i / java::Math::max(1, points - 1);
        if (endsWithKey && !state.isReleased() && next >= pressed)
        {
            state.advance(pressed - second);
            state.release();
            second = pressed;
        }
        state.advance(next - second);
        second = next;
        losses.add(state.isEnded() ? static_cast<double>(SampledEnvelope::SILENCE) : state.getLoss());
    }
}

int SampledEnvelopeCurve::getPointCount() const
{
    return static_cast<int>(losses.size());
}

double SampledEnvelopeCurve::getLoss(int point) const
{
    return losses.get(point);
}
