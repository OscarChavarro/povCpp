#ifndef __VSDK_MIDI_TRACK__
#define __VSDK_MIDI_TRACK__

#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/media/music/MidiEvent.h"

/**
A track of a `MidiSequence`: its events, in the order in which they happen

C++ port of Java's `vsdk.toolkit.media.music.MidiTrack`.
*/
class MidiTrack
{
  private:
    java::ArrayList<MidiEvent> events;

  public:
    MidiTrack();

    void addEvent(const MidiEvent &event);

    int getEventCount() const;

    const MidiEvent &getEvent(int index) const;

    /**
    The tick of the last event, where the track ends; 0 for an empty one
    */
    int getLastTick() const;

    /**
    The name that a meta event gives to the track, or an empty one
    */
    java::String getName() const;
};

#endif
