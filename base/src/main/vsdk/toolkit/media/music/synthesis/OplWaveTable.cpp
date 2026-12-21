#include "java/lang/Math.h"
#include "vsdk/toolkit/media/music/synthesis/OplWaveTable.h"

namespace
{

/// A logarithm so great that its sample is 0
constexpr int SILENCE = 0x1000;
constexpr int LAST_LOGARITHM = 0x1FFF;

} // namespace

constexpr int OplWaveTable::PERIOD;
constexpr int OplWaveTable::HALF;
constexpr int OplWaveTable::QUARTER;
constexpr int OplWaveTable::OCTAVE;

OplWaveTable::OplWaveTable()
{
    for (int i = 0; i < QUARTER; i++)
    {
        sines[i] = static_cast<int>(java::Math::round(
            -OCTAVE * java::Math::log(java::Math::sin((i + 0.5) * java::Math::PI / HALF)) / java::Math::log(2.0)));
    }
    for (int i = 0; i < OCTAVE; i++)
    {
        powers[i] = 2 * static_cast<int>(java::Math::round(1024.0 * java::Math::pow(2.0, (OCTAVE - 1.0 - i) / OCTAVE)));
    }
}

const OplWaveTable &OplWaveTable::getTable()
{
    static const OplWaveTable table;
    return table;
}

int OplWaveTable::sampleOf(int waveform, int phase, int attenuation)
{
    const OplWaveTable &table = getTable();
    const int step = phase & (PERIOD - 1);
    const bool secondHalf = step >= HALF;
    int logarithm;
    bool negative = secondHalf;
    switch (waveform)
    {
    case 1:
        logarithm = secondHalf ? SILENCE : table.sineOf(step);
        negative = false;
        break;
    case 2:
        logarithm = table.sineOf(step);
        negative = false;
        break;
    case 3:
        logarithm = (step & QUARTER) != 0 ? SILENCE : table.sineOf(step);
        negative = false;
        break;
    case 4:
        logarithm = secondHalf ? SILENCE : table.doubleSineOf(step);
        negative = !secondHalf && step >= QUARTER;
        break;
    case 5:
        logarithm = secondHalf ? SILENCE : table.doubleSineOf(step);
        negative = false;
        break;
    case 6:
        logarithm = 0;
        break;
    case 7:
        logarithm = (secondHalf ? PERIOD - 1 - step : step) << 3;
        break;
    default:
        logarithm = table.sineOf(step);
        break;
    }
    logarithm = java::Math::min(LAST_LOGARITHM, logarithm + (attenuation << 3));
    const int sample = table.powers[logarithm & (OCTAVE - 1)] >> (logarithm >> 8);
    // The chip changes the sign by turning its bits over
    return negative ? ~sample : sample;
}

int OplWaveTable::sineOf(int step) const
{
    return sines[(step & QUARTER) != 0 ? QUARTER - 1 - (step & (QUARTER - 1)) : step & (QUARTER - 1)];
}

int OplWaveTable::doubleSineOf(int step) const
{
    const int part = step & (QUARTER / 2 - 1);
    return sines[2 * ((step & (QUARTER / 2)) != 0 ? QUARTER / 2 - 1 - part : part)];
}
