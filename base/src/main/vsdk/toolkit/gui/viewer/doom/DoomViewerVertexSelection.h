#ifndef __DOOM_VIEWER_VERTEX_SELECTION__
#define __DOOM_VIEWER_VERTEX_SELECTION__

#include "java/lang/String.h"

/**
Vertices of a map selected in a viewer of the WAD files of the Doom engine: the name of the lump of the map and the
vertex the user selected in it, or all of them (DoomViewerElementPath).

C++ port of Java's `vsdk.toolkit.gui.viewer.doom.DoomViewerVertexSelection`.
C++ port note: it is a value, copied where Java shares the reference.
*/
class DoomViewerVertexSelection {
private:
    java::String lump;
    int vertex;

public:
    /**
    @param inLump the name of the lump of the map, such as "E1M1"
    @param inVertex the index of the selected vertex among the vertices of the
    map, or -1 when all of them are selected
    */
    DoomViewerVertexSelection(const java::String& inLump, int inVertex);

    const java::String& getLump() const;
    int getVertex() const;
};

inline DoomViewerVertexSelection::DoomViewerVertexSelection(
    const java::String& inLump, int inVertex)
    : lump(inLump), vertex(inVertex)
{
}

inline const java::String& DoomViewerVertexSelection::getLump() const
{
    return lump;
}

inline int DoomViewerVertexSelection::getVertex() const
{
    return vertex;
}

#endif
