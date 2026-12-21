#ifndef __VSDK_DOOM_TEXTURE_COMPOSITION__
#define __VSDK_DOOM_TEXTURE_COMPOSITION__

#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/media/doom/DoomPatchPlacement.h"
#include "vsdk/toolkit/media/doom/DoomPicture.h"
#include "vsdk/toolkit/media/doom/DoomTextureDefinition.h"

/**
A wall texture of the Doom engine seen as what makes it: its definition in
TEXTURE1 or TEXTURE2, the picture of each of its patches, in the order they
are drawn (an empty one for a patch that the WAD has not), and the texture
that they compose

C++ port of Java's `vsdk.toolkit.media.doom.DoomTextureComposition`.
C++ port note: a patch that is used more than once has a copy of its picture
for each time, where Java shares it.
*/
class DoomTextureComposition
{
  private:
    java::String lump;
    int index;
    DoomTextureDefinition definition;
    java::ArrayList<DoomPicture> pictures;
    DoomPicture texture;

  public:
    /**
    @param inLump the name of the lump of the definition, such as "TEXTURE1"
    @param inIndex the place of the texture in that lump
    @param inPictures the picture of each patch of the definition
    */
    DoomTextureComposition(const java::String &inLump, int inIndex, const DoomTextureDefinition &inDefinition,
                           const java::ArrayList<DoomPicture> &inPictures);

    const java::String &getLump() const;
    int getIndex() const;
    const DoomTextureDefinition &getDefinition() const;
    /** @return the texture, with its patches drawn */
    const DoomPicture &getTexture() const;
    int getPatchCount() const;
    const DoomPatchPlacement &getPlacement(int patch) const;
    /** @return the picture of a patch, empty when the WAD has not its lump */
    const DoomPicture &getPatchPicture(int patch) const;
};

inline DoomTextureComposition::DoomTextureComposition(const java::String &inLump, int inIndex,
                                                      const DoomTextureDefinition &inDefinition,
                                                      const java::ArrayList<DoomPicture> &inPictures)
    : lump(inLump), index(inIndex), definition(inDefinition), pictures(inPictures),
      texture(inDefinition.compose(inPictures))
{
}

inline const java::String &DoomTextureComposition::getLump() const
{
    return lump;
}

inline int DoomTextureComposition::getIndex() const
{
    return index;
}

inline const DoomTextureDefinition &DoomTextureComposition::getDefinition() const
{
    return definition;
}

inline const DoomPicture &DoomTextureComposition::getTexture() const
{
    return texture;
}

inline int DoomTextureComposition::getPatchCount() const
{
    return static_cast<int>(pictures.size());
}

inline const DoomPatchPlacement &DoomTextureComposition::getPlacement(int patch) const
{
    return definition.getPatches().get(patch);
}

inline const DoomPicture &DoomTextureComposition::getPatchPicture(int patch) const
{
    return pictures.get(patch);
}

#endif
