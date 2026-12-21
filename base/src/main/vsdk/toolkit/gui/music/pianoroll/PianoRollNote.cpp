#include "vsdk/toolkit/gui/music/pianoroll/PianoRollNote.h"

PianoRollNote::PianoRollNote() : key(0), velocity(0), start(0.0), end(0.0), event(0)
{
}

PianoRollNote::PianoRollNote(int inKey, int inVelocity, double inStart, double inEnd, int inEvent)
    : key(inKey), velocity(inVelocity), start(inStart), end(inEnd), event(inEvent)
{
}
