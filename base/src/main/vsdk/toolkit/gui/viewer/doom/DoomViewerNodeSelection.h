#ifndef __DOOM_VIEWER_NODE_SELECTION__
#define __DOOM_VIEWER_NODE_SELECTION__

#include "java/lang/String.h"

/**
Nodes of the BSP of a map selected in a viewer of the WAD files of the Doom engine: the name of the lump of the map and
the node the user selected in it, or all of them (DoomViewerElementPath).

C++ port of Java's `vsdk.toolkit.gui.viewer.doom.DoomViewerNodeSelection`.
C++ port note: it is a value, copied where Java shares the reference.
*/
class DoomViewerNodeSelection {
private:
    java::String lump;
    int node;

public:
    /**
    @param inLump the name of the lump of the map, such as "E1M1"
    @param inNode the index of the selected node among the nodes of the BSP of
    the map, or -1 when all of them are selected
    */
    DoomViewerNodeSelection(const java::String& inLump, int inNode);

    const java::String& getLump() const;
    int getNode() const;
};

inline DoomViewerNodeSelection::DoomViewerNodeSelection(
    const java::String& inLump, int inNode)
    : lump(inLump), node(inNode)
{
}

inline const java::String& DoomViewerNodeSelection::getLump() const
{
    return lump;
}

inline int DoomViewerNodeSelection::getNode() const
{
    return node;
}

#endif
