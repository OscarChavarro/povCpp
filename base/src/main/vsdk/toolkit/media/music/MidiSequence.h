#ifndef __VSDK_MIDI_SEQUENCE__
#define __VSDK_MIDI_SEQUENCE__

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/media/music/MidiTrack.h"

class MidiEvent;

/**
The music of a Standard MIDI File, whatever the format it was read from: its
format (0: one track; 1: tracks played together; 2: sequences played one by
one), its division (the ticks of a quarter note, or SMPTE frames and ticks
when its high bit is set), and its tracks of events.

`MidiTempoMap` gives the seconds of its ticks, `MidiNote` its notes, and
`MidiPlayer` plays it.

C++ port of Java's `vsdk.toolkit.media.music.MidiSequence`.
*/
class MidiSequence
{
  public:
    static constexpr int ONE_TRACK = 0;
    static constexpr int SIMULTANEOUS_TRACKS = 1;
    static constexpr int SEQUENTIAL_TRACKS = 2;

  private:
    int format;
    int division;
    java::ArrayList<MidiTrack> tracks;

    const MidiEvent &eventAt(int track, const java::ArrayList<int> &next) const;

  public:
    MidiSequence(int inFormat, int inDivision, const java::ArrayList<MidiTrack> &inTracks);

    int getFormat() const;

    int getDivision() const;

    int getTrackCount() const;

    const MidiTrack &getTrack(int track) const;

    /**
    The tick where the last track ends
    */
    int getLastTick() const;

    /**
    Every event of the tracks in the order in which they are played: by their
    ticks, and at the same tick the ones of the first tracks before
    */
    java::ArrayList<MidiEvent> getEventsInOrder() const;
};

inline int MidiSequence::getFormat() const
{
    return format;
}

inline int MidiSequence::getDivision() const
{
    return division;
}

#endif
