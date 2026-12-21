#ifndef __VSDK_PIANO_ROLL_MARKER__
#define __VSDK_PIANO_ROLL_MARKER__

#include "java/lang/String.h"

/**
An event of a `PianoRollTrack` that is not a note: a change of program, of a
controller, of the pitch bend... at a second, with what it says

C++ port of Java's `vsdk.toolkit.gui.music.pianoroll.PianoRollMarker`.
*/
class PianoRollMarker
{
  private:
    double time;
    java::String text;
    int event;

  public:
    // Only used by ArrayList
    PianoRollMarker();

    /**
    @param inEvent the index of the event in the music
    */
    PianoRollMarker(double inTime, const java::String &inText, int inEvent);

    double getTime() const;

    const java::String &getText() const;

    int getEvent() const;
};

inline double PianoRollMarker::getTime() const
{
    return time;
}

inline const java::String &PianoRollMarker::getText() const
{
    return text;
}

inline int PianoRollMarker::getEvent() const
{
    return event;
}

#endif
