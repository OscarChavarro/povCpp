#ifndef __DOOM_VIEWER_COLOR_MAP_SELECTION__
#define __DOOM_VIEWER_COLOR_MAP_SELECTION__

#include "java/lang/String.h"

/**
A light map of a lump of light maps (COLORMAP), as `DoomViewerElementPath`
gives it. It is immutable.

C++ port of Java's `vsdk.toolkit.gui.viewer.doom.DoomViewerColorMapSelection`.
C++ port note: it is a value, copied where Java shares the reference.
*/
class DoomViewerColorMapSelection {
private:
    java::String lump;
    int map;

public:
    /**
    @param lump the name of the lump, such as `"COLORMAP"`
    @param map the index of the map in the lump
    */
    DoomViewerColorMapSelection(const java::String& lump, int map);

    const java::String& getLump() const;
    int getMap() const;
    java::String getMapName() const;
};

inline DoomViewerColorMapSelection::DoomViewerColorMapSelection(
    const java::String& inLump, int inMap)
    : lump(inLump), map(inMap)
{
}

inline const java::String& DoomViewerColorMapSelection::getLump() const
{
    return lump;
}

inline int DoomViewerColorMapSelection::getMap() const
{
    return map;
}

/**
@return the name of the map, such as `"colorMap[0]"`
*/
inline java::String DoomViewerColorMapSelection::getMapName() const
{
    return java::String("colorMap[") +
        java::String::valueOf(static_cast<long>(map)) + "]";
}

#endif
