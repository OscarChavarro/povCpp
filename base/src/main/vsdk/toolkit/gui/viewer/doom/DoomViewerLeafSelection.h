#ifndef __DOOM_VIEWER_LEAF_SELECTION__
#define __DOOM_VIEWER_LEAF_SELECTION__

#include "java/lang/String.h"

/**
Leaves of the BSP of a map (its sub sectors) selected in a viewer of the WAD files of the Doom engine: the name of the
lump of the map and the leaf the user selected in it, or all of them (DoomViewerElementPath).

C++ port of Java's `vsdk.toolkit.gui.viewer.doom.DoomViewerLeafSelection`.
C++ port note: it is a value, copied where Java shares the reference.
*/
class DoomViewerLeafSelection {
private:
    java::String lump;
    int leaf;

public:
    /**
    @param inLump the name of the lump of the map, such as "E1M1"
    @param inLeaf the index of the selected leaf among the leaves of the BSP
    of the map (DoomMap::getLeaves), or -1 when all of them are selected
    */
    DoomViewerLeafSelection(const java::String& inLump, int inLeaf);

    const java::String& getLump() const;
    int getLeaf() const;
};

inline DoomViewerLeafSelection::DoomViewerLeafSelection(
    const java::String& inLump, int inLeaf)
    : lump(inLump), leaf(inLeaf)
{
}

inline const java::String& DoomViewerLeafSelection::getLump() const
{
    return lump;
}

inline int DoomViewerLeafSelection::getLeaf() const
{
    return leaf;
}

#endif
