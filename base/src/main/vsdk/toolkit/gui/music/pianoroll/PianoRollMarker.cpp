#include "vsdk/toolkit/gui/music/pianoroll/PianoRollMarker.h"

PianoRollMarker::PianoRollMarker() : time(0.0), text(), event(0)
{
}

PianoRollMarker::PianoRollMarker(double inTime, const java::String &inText, int inEvent)
    : time(inTime), text(inText), event(inEvent)
{
}
