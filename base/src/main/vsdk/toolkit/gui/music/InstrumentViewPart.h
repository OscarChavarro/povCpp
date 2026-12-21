#ifndef __VSDK_INSTRUMENT_VIEW_PART__
#define __VSDK_INSTRUMENT_VIEW_PART__

#include "vsdk/toolkit/gui/music/InstrumentViewPartKind.h"

/**
A part of an `InstrumentView` that the pointer touches: one of its kinds, with the index of the instrument, of the tab
or of the key of the piano, or with the element that the diagram has there

C++ port of Java's `vsdk.toolkit.gui.music.InstrumentViewPart`.
*/
class InstrumentViewPart
{
  private:
    InstrumentViewPartKind kind;
    int index;

    InstrumentViewPart(InstrumentViewPartKind inKind, int inIndex);

  public:
    static InstrumentViewPart of(InstrumentViewPartKind kind, int index);

    InstrumentViewPartKind getKind() const;

    /**
    The index of an INSTRUMENT, a TAB or a KEY, the element of a DIAGRAM, or -1
    */
    int getIndex() const;

    bool isSameAs(const InstrumentViewPart &other) const;
};

inline InstrumentViewPartKind InstrumentViewPart::getKind() const
{
    return kind;
}

inline int InstrumentViewPart::getIndex() const
{
    return index;
}

#endif
