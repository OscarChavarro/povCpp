#include "vsdk/toolkit/io/music/doom/MusScore.h"

MusScore::MusScore(const MusHeader &inHeader, const MidiSequence &inSequence,
                   const java::ArrayList<int> &inEventIndexes)
    : header(inHeader), sequence(inSequence), eventIndexes(inEventIndexes)
{
}

int MusScore::getEventCount() const
{
    return static_cast<int>(eventIndexes.size());
}

int MusScore::getMidiEventOf(int event) const
{
    return eventIndexes.get(event);
}

int MusScore::findEventOf(int midiEvent) const
{
    // The indexes grow
    int first = 0;
    int last = static_cast<int>(eventIndexes.size()) - 1;
    while (first <= last)
    {
        const int middle = (first + last) / 2;
        const int found = eventIndexes.get(middle);
        if (found == midiEvent)
        {
            return middle;
        }
        if (found < midiEvent)
        {
            first = middle + 1;
        }
        else
        {
            last = middle - 1;
        }
    }
    return -1;
}
