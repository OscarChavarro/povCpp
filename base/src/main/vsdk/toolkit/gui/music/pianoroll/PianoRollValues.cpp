#include "vsdk/toolkit/gui/music/pianoroll/PianoRollValues.h"

PianoRollValues::PianoRollValues(int inFirstValue) : firstValue(inFirstValue), times(), values()
{
}

void PianoRollValues::addChange(double time, int value)
{
    times.add(time);
    values.add(value);
}

int PianoRollValues::getChangeCount() const
{
    return static_cast<int>(times.size());
}

int PianoRollValues::getValueAt(double time) const
{
    int value = firstValue;
    for (int i = 0; i < static_cast<int>(times.size()) && times.get(i) <= time; i++)
    {
        value = values.get(i);
    }
    return value;
}
