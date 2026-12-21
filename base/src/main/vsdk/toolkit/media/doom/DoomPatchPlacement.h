#ifndef __VSDK_DOOM_PATCH_PLACEMENT__
#define __VSDK_DOOM_PATCH_PLACEMENT__

#include "java/lang/String.h"

/**
A patch of a texture (a record of a texture of TEXTURE1 or TEXTURE2): the
name of the patch, its index in PNAMES, which gives the name, and the texel
of the texture where its top left corner goes, which may be outside the
texture
*/
class DoomPatchPlacement
{
  private:
    java::String patchName;
    int originX;
    int originY;
    int patchIndex;

  public:
    // Only used by ArrayList
    DoomPatchPlacement();
    /**
    A placement whose patch is known only by its name
    */
    DoomPatchPlacement(const java::String &inPatchName, int inOriginX, int inOriginY);
    /**
    @param inPatchIndex the index of the patch in PNAMES, or -1 when it is not known
    */
    DoomPatchPlacement(const java::String &inPatchName, int inOriginX, int inOriginY, int inPatchIndex);

    const java::String &getPatchName() const;
    int getOriginX() const;
    int getOriginY() const;
    /** @return the index of the patch in PNAMES, or -1 when it is not known */
    int getPatchIndex() const;
};

inline DoomPatchPlacement::DoomPatchPlacement()
    : patchName(), originX(0), originY(0), patchIndex(-1)
{
}

inline DoomPatchPlacement::DoomPatchPlacement(const java::String &inPatchName, int inOriginX, int inOriginY)
    : patchName(inPatchName), originX(inOriginX), originY(inOriginY), patchIndex(-1)
{
}

inline DoomPatchPlacement::DoomPatchPlacement(const java::String &inPatchName, int inOriginX, int inOriginY,
                                              int inPatchIndex)
    : patchName(inPatchName), originX(inOriginX), originY(inOriginY), patchIndex(inPatchIndex)
{
}

inline const java::String &DoomPatchPlacement::getPatchName() const
{
    return patchName;
}

inline int DoomPatchPlacement::getOriginX() const
{
    return originX;
}

inline int DoomPatchPlacement::getOriginY() const
{
    return originY;
}

inline int DoomPatchPlacement::getPatchIndex() const
{
    return patchIndex;
}

#endif
