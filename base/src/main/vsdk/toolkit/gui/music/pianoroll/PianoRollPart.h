#ifndef __VSDK_PIANO_ROLL_PART__
#define __VSDK_PIANO_ROLL_PART__

#include "vsdk/toolkit/gui/music/pianoroll/PianoRollPartKind.h"

/**
A part of a `PianoRoll` that the pointer touches: one of its kinds, and for the
parts of a track, a note or a marker the index of the track and of the element
in it

C++ port of Java's `vsdk.toolkit.gui.music.pianoroll.PianoRollPart`.
*/
class PianoRollPart
{
  private:
    PianoRollPartKind kind;
    int track;
    int element;

  public:
    PianoRollPart(PianoRollPartKind inKind, int inTrack, int inElement);

    PianoRollPartKind getKind() const;

    /**
    The index of the track, or -1
    */
    int getTrack() const;

    /**
    The index of the note or of the marker in its track, or -1
    */
    int getElement() const;

    bool isSameAs(const PianoRollPart &other) const;
};

inline PianoRollPartKind PianoRollPart::getKind() const
{
    return kind;
}

inline int PianoRollPart::getTrack() const
{
    return track;
}

inline int PianoRollPart::getElement() const
{
    return element;
}

#endif
