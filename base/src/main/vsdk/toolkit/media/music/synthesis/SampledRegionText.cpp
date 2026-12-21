#include "java/lang/Math.h"
#include "vsdk/toolkit/media/music/GeneralMidi.h"
#include "vsdk/toolkit/media/music/synthesis/SampledEnvelope.h"
#include "vsdk/toolkit/media/music/synthesis/SampledOscillation.h"
#include "vsdk/toolkit/media/music/synthesis/SampledRegionText.h"

namespace
{

constexpr double REFERENCE_PITCH = 69.0;
constexpr double REFERENCE_FREQUENCY = 440.0;
constexpr double KEYS_OF_OCTAVE = 12.0;
constexpr double CENTS = 100.0;

/**
As Java, which rounds the halves up
*/
long roundUp(double value)
{
    return static_cast<long>(java::Math::floor(value + 0.5));
}

java::String rounded(double value)
{
    return java::String::valueOf(roundUp(value));
}

} // namespace

java::String SampledRegionText::describeNumber(double value, int decimals)
{
    long unit = 1;
    for (int i = 0; i < decimals; i++)
    {
        unit *= 10;
    }
    const long steps = roundUp(java::Math::abs(value) * unit);
    java::String text = java::String::valueOf(steps % unit);
    while (text.length() < decimals)
    {
        text = java::String("0") + text;
    }
    return java::String(value < 0.0 && steps > 0 ? "-" : "") + java::String::valueOf(steps / unit) +
           (decimals > 0 ? java::String(".") + text : java::String(""));
}

java::String SampledRegionText::describeTime(double seconds)
{
    return seconds < 1.0 ? rounded(1000.0 * seconds) + " ms" : describeNumber(seconds, 2) + " s";
}

java::String SampledRegionText::describeFrequency(double pitch)
{
    return describeNumber(REFERENCE_FREQUENCY * java::Math::pow(2.0, (pitch - REFERENCE_PITCH) / KEYS_OF_OCTAVE), 1) +
           " Hz";
}

java::String SampledRegionText::describePitch(double pitch)
{
    const int key = java::Math::max(0, static_cast<int>(roundUp(pitch)));
    const long cents = roundUp(CENTS * (pitch - key));
    if (cents == 0)
    {
        return GeneralMidi::getNoteName(key);
    }
    return GeneralMidi::getNoteName(key) + (cents > 0 ? " +" : " ") + java::String::valueOf(cents) + " cents";
}

java::String SampledRegionText::describeLoss(double loss)
{
    return loss >= SampledEnvelope::UNHEARD ? java::String("silence") : describeNumber(-loss, 1) + " dB";
}

java::String SampledRegionText::describeBalance(double balance)
{
    const long part = roundUp(100.0 * java::Math::abs(balance));
    return part == 0 ? java::String("center")
                     : java::String::valueOf(part) + " % to the " + (balance < 0.0 ? "left" : "right");
}

java::String SampledRegionText::describeScale(double scale)
{
    return scale == 0.0 ? java::String("every key has the same pitch")
                        : rounded(CENTS * scale) + " cents from key to key";
}

java::String SampledRegionText::describeOscillation(const SampledOscillation &oscillation, bool vibrato)
{
    if (oscillation.isStill())
    {
        return "none";
    }
    return describeNumber(oscillation.getFrequency(), 1) + " Hz, " +
           (vibrato ? rounded(CENTS * oscillation.getDepth()) + " cents"
                    : rounded(100.0 * oscillation.getDepth()) + " % of the loudness") +
           (oscillation.getSweep() > 0.0 ? java::String(", whole in ") + describeTime(oscillation.getSweep())
                                         : java::String(""));
}
