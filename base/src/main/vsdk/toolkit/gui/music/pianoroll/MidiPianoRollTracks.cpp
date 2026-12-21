#include "java/lang/Math.h"
#include "vsdk/toolkit/gui/music/pianoroll/MidiPianoRollTracks.h"
#include "vsdk/toolkit/gui/music/pianoroll/PianoRollMarker.h"
#include "vsdk/toolkit/gui/music/pianoroll/PianoRollNote.h"
#include "vsdk/toolkit/gui/music/pianoroll/PianoRollTrack.h"
#include "vsdk/toolkit/gui/music/pianoroll/PianoRollValues.h"
#include "vsdk/toolkit/media/music/GeneralMidi.h"
#include "vsdk/toolkit/media/music/MidiEvent.h"
#include "vsdk/toolkit/media/music/MidiEventCommand.h"
#include "vsdk/toolkit/media/music/MidiEventController.h"
#include "vsdk/toolkit/media/music/MidiNote.h"
#include "vsdk/toolkit/media/music/MidiSequence.h"
#include "vsdk/toolkit/media/music/MidiTempoMap.h"
#include "vsdk/toolkit/media/music/MidiTrack.h"

java::ArrayList<PianoRollTrack> MidiPianoRollTracks::tracksOf(const MidiSequence &sequence)
{
    MidiTrack track;
    const java::ArrayList<MidiEvent> events = sequence.getEventsInOrder();
    for (int i = 0; i < static_cast<int>(events.size()); i++)
    {
        track.addEvent(events.get(i));
    }
    const MidiTempoMap map(sequence);
    const java::ArrayList<MidiNote> notes = MidiNote::notesOf(track);
    java::ArrayList<PianoRollTrack> tracks;
    for (int channel = 0; channel < GeneralMidi::CHANNELS; channel++)
    {
        tracks.add(trackOf(channel, track, notes, map));
    }
    return tracks;
}

PianoRollTrack MidiPianoRollTracks::trackOf(int channel, const MidiTrack &track, const java::ArrayList<MidiNote> &notes,
                                            const MidiTempoMap &map)
{
    java::ArrayList<PianoRollNote> ownNotes;
    for (int i = 0; i < static_cast<int>(notes.size()); i++)
    {
        const MidiNote &note = notes.get(i);
        if (note.getChannel() == channel)
        {
            ownNotes.add(PianoRollNote(note.getKey(), note.getVelocity(), map.getSeconds(note.getStartTick()),
                                       map.getSeconds(note.getEndTick()), note.getEventIndex()));
        }
    }
    java::ArrayList<PianoRollMarker> markers;
    PianoRollValues volumes(GeneralMidi::DEFAULT_VOLUME);
    PianoRollValues pans(GeneralMidi::CENTERED_PAN);
    int program = -1;
    for (int i = 0; i < track.getEventCount(); i++)
    {
        const MidiEvent &event = track.getEvent(i);
        if (event.getChannel() != channel || event.isKeyPress() || event.isKeyRelease())
        {
            continue;
        }
        const double time = map.getSeconds(event.getTick());
        markers.add(PianoRollMarker(time, event.describe(), i));
        if (event.getCommand() == MidiEventCommand::PROGRAM_CHANGE && program < 0)
        {
            program = event.getData(0);
        }
        if (event.getController() == MidiEventController::VOLUME)
        {
            volumes.addChange(time, event.getData(1));
        }
        if (event.getController() == MidiEventController::PAN)
        {
            pans.addChange(time, event.getData(1));
        }
    }
    const bool percussion = channel == GeneralMidi::PERCUSSION_CHANNEL;
    return PianoRollTrack(
        channel + 1, percussion ? java::String("Percussion") : GeneralMidi::getProgramName(java::Math::max(0, program)),
        percussion ? percussionNames() : java::ArrayList<java::String>(), ownNotes, markers, volumes, pans);
}

java::ArrayList<java::String> MidiPianoRollTracks::percussionNames()
{
    java::ArrayList<java::String> names;
    for (int key = 0; key < GeneralMidi::KEYS; key++)
    {
        names.add(GeneralMidi::getPercussionName(key));
    }
    return names;
}
