#ifndef __VSDK_MUS_SCORE__
#define __VSDK_MUS_SCORE__

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/music/doom/MusHeader.h"
#include "vsdk/toolkit/media/music/MidiSequence.h"

/**
A music lump of the Doom engine (MUS) already converted to MIDI: its header,
its music as a `MidiSequence` of one track, and which event of that track is
each event of the lump, since the conversion adds some. Nothing above the
reader knows the events of MUS.

C++ port of Java's `vsdk.toolkit.io.music.doom.MusScore`.
*/
class MusScore
{
  private:
    MusHeader header;
    MidiSequence sequence;
    java::ArrayList<int> eventIndexes;

  public:
    MusScore(const MusHeader &inHeader, const MidiSequence &inSequence, const java::ArrayList<int> &inEventIndexes);

    const MusHeader &getHeader() const;

    const MidiSequence &getSequence() const;

    /**
    The events of the lump
    */
    int getEventCount() const;

    /**
    The event of the track of the sequence made from an event of the lump
    */
    int getMidiEventOf(int event) const;

    /**
    The event of the lump from which an event of the track was made, or -1
    for one that the conversion added
    */
    int findEventOf(int midiEvent) const;
};

inline const MusHeader &MusScore::getHeader() const
{
    return header;
}

inline const MidiSequence &MusScore::getSequence() const
{
    return sequence;
}

#endif
