#include "vsdk/toolkit/media/music/GeneralMidi.h"
#include "vsdk/toolkit/media/music/MidiEvent.h"
#include "vsdk/toolkit/media/music/MidiEventController.h"
#include "vsdk/toolkit/media/music/MidiNote.h"
#include "vsdk/toolkit/media/music/MidiTrack.h"

MidiNote::MidiNote() : channel(0), key(0), velocity(0), startTick(0), endTick(0), eventIndex(0)
{
}

MidiNote::MidiNote(int inChannel, int inKey, int inVelocity, int inStartTick, int inEndTick, int inEventIndex)
    : channel(inChannel), key(inKey), velocity(inVelocity), startTick(inStartTick), endTick(inEndTick),
      eventIndex(inEventIndex)
{
}

java::ArrayList<MidiNote> MidiNote::notesOf(const MidiTrack &track)
{
    // The tick where the note of each event ends, for the events that press a key
    java::ArrayList<int> endTicks;
    // The event that pressed each key of each channel and was not released yet
    int pressedBy[GeneralMidi::CHANNELS * GeneralMidi::KEYS];
    for (int at = 0; at < GeneralMidi::CHANNELS * GeneralMidi::KEYS; at++)
    {
        pressedBy[at] = -1;
    }
    for (int i = 0; i < track.getEventCount(); i++)
    {
        const MidiEvent &event = track.getEvent(i);
        const int firstKey = event.getChannel() * GeneralMidi::KEYS;
        endTicks.add(track.getLastTick());
        if (event.isKeyPress() || event.isKeyRelease())
        {
            release(pressedBy, firstKey + event.getData(0), endTicks, event.getTick());
            pressedBy[firstKey + event.getData(0)] = event.isKeyPress() ? i : -1;
        }
        else if (silencesItsChannel(event))
        {
            for (int key = 0; key < GeneralMidi::KEYS; key++)
            {
                release(pressedBy, firstKey + key, endTicks, event.getTick());
            }
        }
    }
    java::ArrayList<MidiNote> notes;
    for (int i = 0; i < track.getEventCount(); i++)
    {
        const MidiEvent &event = track.getEvent(i);
        if (event.isKeyPress())
        {
            notes.add(
                MidiNote(event.getChannel(), event.getData(0), event.getData(1), event.getTick(), endTicks.get(i), i));
        }
    }
    return notes;
}

void MidiNote::release(int *pressedBy, int at, java::ArrayList<int> &endTicks, int tick)
{
    if (pressedBy[at] >= 0)
    {
        endTicks.set(pressedBy[at], tick);
        pressedBy[at] = -1;
    }
}

bool MidiNote::silencesItsChannel(const MidiEvent &event)
{
    return event.getController() == MidiEventController::ALL_NOTES_OFF ||
           event.getController() == MidiEventController::ALL_SOUNDS_OFF;
}
