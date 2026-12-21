#include "java/lang/Math.h"
#include "vsdk/toolkit/media/music/synthesis/FmEnvelopeCurve.h"
#include "vsdk/toolkit/media/music/synthesis/FmOperator.h"
#include "vsdk/toolkit/media/music/synthesis/FmSynthesizerOperator.h"

namespace
{

/// The steps of a second: the envelopes of the chips change in milliseconds
constexpr int STEPS_PER_SECOND = 1000;

} // namespace

FmEnvelopeCurve::FmEnvelopeCurve(const FmOperator &data, double frequency, double pressed, double released, int points)
{
    FmSynthesizerOperator monitored;
    monitored.start(data, STEPS_PER_SECOND, frequency);
    const int release = static_cast<int>(java::Math::round(pressed * STEPS_PER_SECOND));
    const int steps = static_cast<int>(java::Math::round((pressed + released) * STEPS_PER_SECOND));
    for (int i = 0; i <= steps && losses.size() < points; i++)
    {
        if (i == release)
        {
            monitored.release();
        }
        while (losses.size() < points &&
               static_cast<long>(losses.size()) * steps <= static_cast<long>(i) * (points - 1))
        {
            losses.add(monitored.getLoss());
        }
        monitored.startBlock(1, 0.0);
    }
}

int FmEnvelopeCurve::getPointCount() const
{
    return static_cast<int>(losses.size());
}

double FmEnvelopeCurve::getLoss(int point) const
{
    return losses.get(point);
}
