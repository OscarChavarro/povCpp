#include "vsdk/toolkit/gui/music/pianoroll/PianoRollPart.h"

PianoRollPart::PianoRollPart(PianoRollPartKind inKind, int inTrack, int inElement)
    : kind(inKind), track(inTrack), element(inElement)
{
}

bool PianoRollPart::isSameAs(const PianoRollPart &other) const
{
    return kind == other.kind && track == other.track && element == other.element;
}
