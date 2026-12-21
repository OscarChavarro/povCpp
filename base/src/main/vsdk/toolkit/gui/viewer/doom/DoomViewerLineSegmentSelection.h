#ifndef __DOOM_VIEWER_LINE_SEGMENT_SELECTION__
#define __DOOM_VIEWER_LINE_SEGMENT_SELECTION__

#include "java/lang/String.h"

/**
Line segments of the BSP of a map (its segs) selected in a viewer of the WAD files of the Doom engine: the name of the
lump of the map and the line segment the user selected in it, or all of them (DoomViewerElementPath).

C++ port of Java's `vsdk.toolkit.gui.viewer.doom.DoomViewerLineSegmentSelection`.
C++ port note: it is a value, copied where Java shares the reference.
*/
class DoomViewerLineSegmentSelection {
private:
    java::String lump;
    int lineSegment;

public:
    /**
    @param inLump the name of the lump of the map, such as "E1M1"
    @param inLineSegment the index of the selected line segment among the line
    segments of the BSP of the map (DoomMap::getLineSegments), or -1 when all
    of them are selected
    */
    DoomViewerLineSegmentSelection(const java::String& inLump,
                                   int inLineSegment);

    const java::String& getLump() const;
    int getLineSegment() const;
};

inline DoomViewerLineSegmentSelection::DoomViewerLineSegmentSelection(
    const java::String& inLump, int inLineSegment)
    : lump(inLump), lineSegment(inLineSegment)
{
}

inline const java::String& DoomViewerLineSegmentSelection::getLump() const
{
    return lump;
}

inline int DoomViewerLineSegmentSelection::getLineSegment() const
{
    return lineSegment;
}

#endif
