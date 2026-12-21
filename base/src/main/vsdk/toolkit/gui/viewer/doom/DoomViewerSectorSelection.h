#ifndef __DOOM_VIEWER_SECTOR_SELECTION__
#define __DOOM_VIEWER_SECTOR_SELECTION__

#include "java/lang/String.h"

/**
Sectors of a map selected in a viewer of the WAD files of the Doom engine: the name of the lump of the map and
the sector the user selected in it, or all of them (DoomViewerElementPath).

C++ port of Java's `vsdk.toolkit.gui.viewer.doom.DoomViewerSectorSelection`.
C++ port note: it is a value, copied where Java shares the reference.
*/
class DoomViewerSectorSelection {
private:
    java::String lump;
    int sector;

public:
    /**
    @param inLump the name of the lump of the map, such as "E1M1"
    @param inSector the index of the selected sector among the sectors of the
    map, or -1 when all of them are selected
    */
    DoomViewerSectorSelection(const java::String& inLump, int inSector);

    const java::String& getLump() const;
    int getSector() const;
};

inline DoomViewerSectorSelection::DoomViewerSectorSelection(
    const java::String& inLump, int inSector)
    : lump(inLump), sector(inSector)
{
}

inline const java::String& DoomViewerSectorSelection::getLump() const
{
    return lump;
}

inline int DoomViewerSectorSelection::getSector() const
{
    return sector;
}

#endif
