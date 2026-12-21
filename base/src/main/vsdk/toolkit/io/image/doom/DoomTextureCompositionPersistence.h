#ifndef __VSDK_DOOM_TEXTURE_COMPOSITION_PERSISTENCE__
#define __VSDK_DOOM_TEXTURE_COMPOSITION_PERSISTENCE__

#include "java/lang/String.h"

class DoomTextureComposition;
class PersistenceElement;
class WadDirectory;

/**
Reads, from the element that holds a whole WAD file, one wall texture with
the picture of each of its patches (DoomTextureComposition): its definition
in TEXTURE1 or TEXTURE2, the names of PNAMES and the lumps of the patches,
the last one of each name, as the engine finds them. A patch that is used
more than once is read once. A texture that the WAD has not, or a lump that
can not be read, throws java::IOException.

C++ port of Java's `vsdk.toolkit.io.image.doom.DoomTextureCompositionPersistence`.
C++ port note: the composition is a new object owned by the caller.
*/
class DoomTextureCompositionPersistence
{
  private:
    DoomTextureCompositionPersistence();

    static int seekLump(PersistenceElement &wad, const WadDirectory &directory, const java::String &name);

  public:
    /**
    @param wad the element that holds the whole WAD file
    @param directory its directory
    @param lump the lump of the definition, "TEXTURE1" or "TEXTURE2"
    @param texture the place of the texture in that lump
    @return the composition, owned by the caller
    */
    static DoomTextureComposition *importComposition(PersistenceElement &wad, const WadDirectory &directory,
                                                     const java::String &lump, int texture);
};

#endif
