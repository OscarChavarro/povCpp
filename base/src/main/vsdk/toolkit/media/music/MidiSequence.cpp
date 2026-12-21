#include "java/lang/Math.h"
#include "vsdk/toolkit/media/music/MidiEvent.h"
#include "vsdk/toolkit/media/music/MidiSequence.h"

constexpr int MidiSequence::ONE_TRACK;
constexpr int MidiSequence::SIMULTANEOUS_TRACKS;
constexpr int MidiSequence::SEQUENTIAL_TRACKS;

MidiSequence::MidiSequence(int inFormat, int inDivision, const java::ArrayList<MidiTrack> &inTracks)
    : format(inFormat), division(inDivision), tracks(inTracks)
{
}

int MidiSequence::getTrackCount() const
{
    return static_cast<int>(tracks.size());
}

const MidiTrack &MidiSequence::getTrack(int track) const
{
    return tracks.get(track);
}

int MidiSequence::getLastTick() const
{
    int last = 0;
    for (int i = 0; i < static_cast<int>(tracks.size()); i++)
    {
        last = java::Math::max(last, tracks.get(i).getLastTick());
    }
    return last;
}

java::ArrayList<MidiEvent> MidiSequence::getEventsInOrder() const
{
    java::ArrayList<int> next;
    for (int i = 0; i < static_cast<int>(tracks.size()); i++)
    {
        next.add(0);
    }
    java::ArrayList<MidiEvent> ordered;
    for (;;)
    {
        int first = -1;
        for (int i = 0; i < static_cast<int>(tracks.size()); i++)
        {
            if (next.get(i) < tracks.get(i).getEventCount() &&
                (first < 0 || eventAt(i, next).getTick() < eventAt(first, next).getTick()))
            {
                first = i;
            }
        }
        if (first < 0)
        {
            return ordered;
        }
        ordered.add(eventAt(first, next));
        next.set(first, next.get(first) + 1);
    }
}

const MidiEvent &MidiSequence::eventAt(int track, const java::ArrayList<int> &next) const
{
    return tracks.get(track).getEvent(next.get(track));
}
