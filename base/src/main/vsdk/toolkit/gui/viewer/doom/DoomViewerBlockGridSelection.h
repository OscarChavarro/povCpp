#ifndef __DOOM_VIEWER_BLOCK_GRID_SELECTION__
#define __DOOM_VIEWER_BLOCK_GRID_SELECTION__

#include "java/lang/String.h"

/**
The BLOCKMAP of a map selected in a viewer of the WAD files of the Doom engine
(DoomViewerElementPath): the name of the lump of the map and what the user
selected in it: the whole grid (block and list -1), the offset of a block,
or a list of lines, and maybe one of its words.

C++ port of Java's `vsdk.toolkit.gui.viewer.doom.DoomViewerBlockGridSelection`.
C++ port note: it is a value, copied where Java shares the reference.
*/
class DoomViewerBlockGridSelection {
private:
    java::String lump;
    int block;
    int list;
    int word;

public:
    /**
    @param inLump the name of the lump of the map, such as "E1M1"
    @param inBlock the block of the selected offset, or -1
    @param inList the index of the selected list, in the order of the lump, or -1
    @param inWord the index of the selected word of the list, from its head, or -1
    */
    DoomViewerBlockGridSelection(const java::String& inLump, int inBlock,
                                 int inList, int inWord);

    const java::String& getLump() const;
    int getBlock() const;
    int getList() const;
    int getWord() const;
};

inline DoomViewerBlockGridSelection::DoomViewerBlockGridSelection(
    const java::String& inLump, int inBlock, int inList, int inWord)
    : lump(inLump), block(inBlock), list(inList), word(inWord)
{
}

inline const java::String& DoomViewerBlockGridSelection::getLump() const
{
    return lump;
}

inline int DoomViewerBlockGridSelection::getBlock() const
{
    return block;
}

inline int DoomViewerBlockGridSelection::getList() const
{
    return list;
}

inline int DoomViewerBlockGridSelection::getWord() const
{
    return word;
}

#endif
