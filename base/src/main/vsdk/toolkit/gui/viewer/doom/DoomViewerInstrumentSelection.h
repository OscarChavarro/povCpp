#ifndef __VSDK_DOOM_VIEWER_INSTRUMENT_SELECTION__
#define __VSDK_DOOM_VIEWER_INSTRUMENT_SELECTION__

#include "java/lang/String.h"
#include "vsdk/toolkit/media/music/synthesis/FmInstrumentPart.h"

/**
What an element path names of the instruments of the FM synthesis of a WAD (the GENMIDI lump)

C++ port of Java's `vsdk.toolkit.gui.viewer.doom.DoomViewerInstrumentSelection`.
C++ port note: it is a value, copied where Java shares the reference.
*/
class DoomViewerInstrumentSelection
{
  private:
    java::String lump;
    int instrument;
    FmInstrumentPart part;

  public:
    /**
    @param inInstrument the index of the instrument, the programs first and then the percussion, or -1 for the lump
    */
    DoomViewerInstrumentSelection(const java::String &inLump, int inInstrument, const FmInstrumentPart &inPart);

    const java::String &getLump() const;

    int getInstrument() const;

    const FmInstrumentPart &getPart() const;
};

inline DoomViewerInstrumentSelection::DoomViewerInstrumentSelection(const java::String &inLump, int inInstrument,
                                                                    const FmInstrumentPart &inPart)
    : lump(inLump), instrument(inInstrument), part(inPart)
{
}

inline const java::String &DoomViewerInstrumentSelection::getLump() const
{
    return lump;
}

inline int DoomViewerInstrumentSelection::getInstrument() const
{
    return instrument;
}

inline const FmInstrumentPart &DoomViewerInstrumentSelection::getPart() const
{
    return part;
}

#endif
