#ifndef __VSDK_MIDI_PIANO_ROLL_TRACKS__
#define __VSDK_MIDI_PIANO_ROLL_TRACKS__

#include "java/lang/String.h"
#include "java/util/ArrayList.txx"

class MidiNote;
class MidiSequence;
class MidiTempoMap;
class MidiTrack;
class PianoRollTrack;

/**
Makes the tracks of a `PianoRoll` from a `MidiSequence`: one for each channel of
MIDI, numbered from 1, with the name of its first instrument of General MIDI.
The index of an event is its place in `MidiSequence.getEventsInOrder`, which in
a sequence of one track is its place in that track.

C++ port of Java's `vsdk.toolkit.gui.music.pianoroll.MidiPianoRollTracks`.
*/
class MidiPianoRollTracks
{
  private:
    MidiPianoRollTracks();

    static PianoRollTrack trackOf(int channel, const MidiTrack &track, const java::ArrayList<MidiNote> &notes,
                                  const MidiTempoMap &map);

    static java::ArrayList<java::String> percussionNames();

  public:
    /**
    The 16 tracks of a sequence: the channels that it does not use are empty
    */
    static java::ArrayList<PianoRollTrack> tracksOf(const MidiSequence &sequence);
};

#endif
