#ifndef __DOOM_VIEWER_TEXTURE_SELECTION__
#define __DOOM_VIEWER_TEXTURE_SELECTION__

#include "java/lang/String.h"

/**
A wall texture of TEXTURE1 or TEXTURE2, and the patch of it the user points
to, as `DoomViewerElementPath` gives them. It is immutable.

C++ port of Java's `vsdk.toolkit.gui.viewer.doom.DoomViewerTextureSelection`.
C++ port note: it is a value, copied where Java shares the reference.
*/
class DoomViewerTextureSelection {
private:
    java::String lump;
    int texture;
    int patch;

public:
    /**
    @param lump the name of the lump, such as `"TEXTURE1"`
    @param texture the index of the texture in the lump
    @param patch the index of the selected patch in the texture, or -1 for
    none
    */
    DoomViewerTextureSelection(const java::String& lump, int texture,
                               int patch);

    const java::String& getLump() const;
    int getTexture() const;

    /**
    @return the index of the selected patch, or -1 for none
    */
    int getPatch() const;
};

inline DoomViewerTextureSelection::DoomViewerTextureSelection(
    const java::String& inLump, int inTexture, int inPatch)
    : lump(inLump), texture(inTexture), patch(inPatch)
{
}

inline const java::String& DoomViewerTextureSelection::getLump() const
{
    return lump;
}

inline int DoomViewerTextureSelection::getTexture() const
{
    return texture;
}

inline int DoomViewerTextureSelection::getPatch() const
{
    return patch;
}

#endif
