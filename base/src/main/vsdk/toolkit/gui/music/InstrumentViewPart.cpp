#include "vsdk/toolkit/gui/music/InstrumentViewPart.h"
#include "vsdk/toolkit/gui/music/InstrumentViewPartKind.h"

InstrumentViewPart::InstrumentViewPart(InstrumentViewPartKind inKind, int inIndex) : kind(inKind), index(inIndex)
{
}

InstrumentViewPart InstrumentViewPart::of(InstrumentViewPartKind kind, int index)
{
    return InstrumentViewPart(kind, index);
}

bool InstrumentViewPart::isSameAs(const InstrumentViewPart &other) const
{
    return kind == other.kind && index == other.index;
}
