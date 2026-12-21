#include "java/lang/Math.h"
#include "vsdk/toolkit/media/music/synthesis/SampledOscillation.h"

SampledOscillation::SampledOscillation(double inFrequency, double inDepth, double inSweep)
    : frequency(inFrequency), depth(inDepth), sweep(inSweep)
{
}

SampledOscillation SampledOscillation::still()
{
    return SampledOscillation(0.0, 0.0, 0.0);
}

double SampledOscillation::valueAt(double second) const
{
    const double part = second < sweep ? second / sweep : 1.0;
    return part * java::Math::sin(2.0 * java::Math::PI * frequency * second);
}
