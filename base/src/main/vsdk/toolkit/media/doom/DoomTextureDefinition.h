#ifndef __VSDK_DOOM_TEXTURE_DEFINITION__
#define __VSDK_DOOM_TEXTURE_DEFINITION__

#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/media/doom/DoomPatchPlacement.h"
#include "vsdk/toolkit/media/doom/DoomPicture.h"

/**
A wall texture of the Doom engine, as TEXTURE1 and TEXTURE2 define it: a
name, a size and the patches that make it, in the order they are drawn
*/
class DoomTextureDefinition
{
  private:
    java::String name;
    int width;
    int height;
    java::ArrayList<DoomPatchPlacement> patches;

  public:
    DoomTextureDefinition();
    DoomTextureDefinition(const java::String &inName, int inWidth, int inHeight,
                          const java::ArrayList<DoomPatchPlacement> &inPatches);

    const java::String &getName() const;
    int getWidth() const;
    int getHeight() const;
    const java::ArrayList<DoomPatchPlacement> &getPatches() const;

    /**
    The texture: the pictures of its patches (in the order of getPatches();
    an empty picture for a patch that is missing) drawn over a transparent
    texture, each one at its origin and cut to the texture
    */
    DoomPicture compose(const java::ArrayList<DoomPicture> &pictures) const;
};

inline const java::String &DoomTextureDefinition::getName() const
{
    return name;
}

inline int DoomTextureDefinition::getWidth() const
{
    return width;
}

inline int DoomTextureDefinition::getHeight() const
{
    return height;
}

inline const java::ArrayList<DoomPatchPlacement> &DoomTextureDefinition::getPatches() const
{
    return patches;
}

#endif
