#ifndef __DOOM_VIEWER_THING_SELECTION__
#define __DOOM_VIEWER_THING_SELECTION__

#include "java/lang/String.h"

/**
Things of a map selected in a viewer of the WAD files of the Doom engine: the name of the lump of the map and the
thing the user selected in it, or all of them (DoomViewerElementPath).

C++ port of Java's `vsdk.toolkit.gui.viewer.doom.DoomViewerThingSelection`.
C++ port note: it is a value, copied where Java shares the reference.
*/
class DoomViewerThingSelection {
private:
    java::String lump;
    int thing;

public:
    /**
    @param inLump the name of the lump of the map, such as "E1M1"
    @param inThing the index of the selected thing among the things of the
    map, or -1 when all of them are selected
    */
    DoomViewerThingSelection(const java::String& inLump, int inThing);

    const java::String& getLump() const;
    int getThing() const;
};

inline DoomViewerThingSelection::DoomViewerThingSelection(
    const java::String& inLump, int inThing)
    : lump(inLump), thing(inThing)
{
}

inline const java::String& DoomViewerThingSelection::getLump() const
{
    return lump;
}

inline int DoomViewerThingSelection::getThing() const
{
    return thing;
}

#endif
