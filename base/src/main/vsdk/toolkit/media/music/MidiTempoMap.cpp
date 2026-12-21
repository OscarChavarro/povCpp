#include "java/lang/Math.h"
#include "vsdk/toolkit/media/music/MidiEvent.h"
#include "vsdk/toolkit/media/music/MidiEventMetaType.h"
#include "vsdk/toolkit/media/music/MidiSequence.h"
#include "vsdk/toolkit/media/music/MidiTempoMap.h"

namespace
{

constexpr double MICROSECONDS = 1000000.0;

}

constexpr int MidiTempoMap::DEFAULT_TEMPO;

MidiTempoMap::MidiTempoMap(const MidiSequence &sequence) : ticks(), starts(), tickLengths()
{
    const int division = sequence.getDivision();
    if ((division & 0x8000) != 0)
    {
        // The high byte is minus the frames of a second, and the low one the ticks of a frame
        const int framesPerSecond = 256 - (division >> 8);
        addTempo(0, 0.0, 1.0 / java::Math::max(1, framesPerSecond * (division & 0xFF)));
        return;
    }
    const double ticksPerQuarter = java::Math::max(1, division);
    addTempo(0, 0.0, DEFAULT_TEMPO / MICROSECONDS / ticksPerQuarter);
    const java::ArrayList<MidiEvent> events = sequence.getEventsInOrder();
    for (int i = 0; i < static_cast<int>(events.size()); i++)
    {
        const MidiEvent &event = events.get(i);
        if (event.getMetaType() == MidiEventMetaType::TEMPO)
        {
            addTempo(event.getTick(), getSeconds(event.getTick()), event.getTempo() / MICROSECONDS / ticksPerQuarter);
        }
    }
}

void MidiTempoMap::addTempo(int tick, double start, double tickLength)
{
    ticks.add(tick);
    starts.add(start);
    tickLengths.add(tickLength);
}

double MidiTempoMap::getSeconds(double tick) const
{
    int tempo = static_cast<int>(ticks.size()) - 1;
    while (tempo > 0 && ticks.get(tempo) > tick)
    {
        tempo--;
    }
    return starts.get(tempo) + (tick - ticks.get(tempo)) * tickLengths.get(tempo);
}

double MidiTempoMap::getTick(double seconds) const
{
    int tempo = static_cast<int>(starts.size()) - 1;
    while (tempo > 0 && starts.get(tempo) > seconds)
    {
        tempo--;
    }
    return ticks.get(tempo) + (seconds - starts.get(tempo)) / tickLengths.get(tempo);
}
