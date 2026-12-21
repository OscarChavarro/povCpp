#ifndef __DOOM_VIEWER_LINE_SIDE_SELECTION__
#define __DOOM_VIEWER_LINE_SIDE_SELECTION__

#include "java/lang/String.h"

/**
Sides of the lines of a map selected in a viewer of the WAD files of the Doom engine: the name of the lump of the map and
the side the user selected in it, or all of them (DoomViewerElementPath).

C++ port of Java's `vsdk.toolkit.gui.viewer.doom.DoomViewerLineSideSelection`.
C++ port note: it is a value, copied where Java shares the reference.
*/
class DoomViewerLineSideSelection {
private:
    java::String lump;
    int lineSide;

public:
    /**
    @param inLump the name of the lump of the map, such as "E1M1"
    @param inLineSide the index of the selected side among the sides of the
    map, or -1 when all of them are selected
    */
    DoomViewerLineSideSelection(const java::String& inLump, int inLineSide);

    const java::String& getLump() const;
    int getLineSide() const;
};

inline DoomViewerLineSideSelection::DoomViewerLineSideSelection(
    const java::String& inLump, int inLineSide)
    : lump(inLump), lineSide(inLineSide)
{
}

inline const java::String& DoomViewerLineSideSelection::getLump() const
{
    return lump;
}

inline int DoomViewerLineSideSelection::getLineSide() const
{
    return lineSide;
}

#endif
