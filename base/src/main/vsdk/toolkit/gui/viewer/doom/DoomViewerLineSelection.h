#ifndef __DOOM_VIEWER_LINE_SELECTION__
#define __DOOM_VIEWER_LINE_SELECTION__

#include "java/lang/String.h"

/**
Lines of a map selected in a viewer of the WAD files of the Doom engine: the name of the lump of the map and the
line the user selected in it, or all of them (DoomViewerElementPath).

C++ port of Java's `vsdk.toolkit.gui.viewer.doom.DoomViewerLineSelection`.
C++ port note: it is a value, copied where Java shares the reference.
*/
class DoomViewerLineSelection {
private:
    java::String lump;
    int line;

public:
    /**
    @param inLump the name of the lump of the map, such as "E1M1"
    @param inLine the index of the selected line among the lines of the
    map, or -1 when all of them are selected
    */
    DoomViewerLineSelection(const java::String& inLump, int inLine);

    const java::String& getLump() const;
    int getLine() const;
};

inline DoomViewerLineSelection::DoomViewerLineSelection(
    const java::String& inLump, int inLine)
    : lump(inLump), line(inLine)
{
}

inline const java::String& DoomViewerLineSelection::getLump() const
{
    return lump;
}

inline int DoomViewerLineSelection::getLine() const
{
    return line;
}

#endif
