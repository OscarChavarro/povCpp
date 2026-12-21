#ifndef __VSDK_DOOM_TEXTURE_DEFINITION_PERSISTENCE__
#define __VSDK_DOOM_TEXTURE_DEFINITION_PERSISTENCE__

#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/media/doom/DoomPatchNames.h"
#include "vsdk/toolkit/media/doom/DoomTextureDefinition.h"

class PersistenceElement;

/**
Reads the names of the patches (PNAMES: a count and names of 8 characters)
and the definitions of the wall textures (TEXTURE1, TEXTURE2: a count, the
offset of each texture, and the textures). A texture has a name, a flag of
masked, a width and a height, in Doom, Heretic and Hexen an unused int, a
count of patches and the patches: the origin, the index in PNAMES and, but
in Strife, two unused shorts. The format of Strife is recognized by the
sizes of the records, the distances between the offsets. Each field is read
on its own, inside the labels of the textures and the patches, whose texts
tell the index of each patch with its name in PNAMES. A lump that does not
follow the format throws java::IOException.

C++ port of Java's `vsdk.toolkit.io.image.doom.DoomTextureDefinitionPersistence`.
*/
class DoomTextureDefinitionPersistence
{
  private:
    // Sizes of the records: a texture without its patches, and a patch
    static constexpr int DOOM_TEXTURE_SIZE = 22;
    static constexpr int DOOM_PATCH_SIZE = 10;
    static constexpr int STRIFE_TEXTURE_SIZE = 18;
    static constexpr int STRIFE_PATCH_SIZE = 6;
    static constexpr int COUNT_SIZE = 4;
    static constexpr int OFFSET_SIZE = 4;
    static constexpr int TEXTURE_NAME_SIZE = 8;

    static constexpr const char *PATCH_NAMES_TYPE = "vsdk.toolkit.media.doom.DoomPatchNames";
    static constexpr const char *NAMES_TYPE = "java.lang.String[]";
    static constexpr const char *TEXTURES_TYPE = "vsdk.toolkit.media.doom.DoomTextureDefinition[]";
    static constexpr const char *TEXTURE_TYPE = "vsdk.toolkit.media.doom.DoomTextureDefinition";
    static constexpr const char *OFFSETS_TYPE = "textureOffsets";
    static constexpr const char *PLACEMENTS_TYPE = "vsdk.toolkit.media.doom.DoomPatchPlacement[]";
    static constexpr const char *PLACEMENT_TYPE = "vsdk.toolkit.media.doom.DoomPatchPlacement";
    static constexpr const char *PATCH_INDEX_TYPE = "patchIndex";

    DoomTextureDefinitionPersistence();

    /**
    Whether the textures follow each other with the given sizes of records
    @param ends the offset of each texture but the first one and, optionally, the end of the last one
    */
    static bool hasSizes(const java::ArrayList<int> &ends, int firstOffset, int textureSize, int patchSize);

    /**
    Whether the records of the textures have the sizes of Strife; those of Doom are taken when both ones fit
    */
    static bool isStrife(const java::ArrayList<int> &offsets, int length);

    static void fail(const char *message);

    /**
    C++ port note: the reads of the element, which throw java::IOException
    when they fail, as those of the Java element do
    */
    static void check(int status);
    static int readInt16LE(PersistenceElement &in);
    static int readInt32LE(PersistenceElement &in);

    /**
    @param start the position of the lump in the element
    @param offsets the position of each texture in the lump
    */
    static java::ArrayList<DoomTextureDefinition> importTextures(PersistenceElement &in, long start, int length,
                                                                 const java::ArrayList<int> &offsets,
                                                                 const DoomPatchNames &patchNames);

    /**
    @param room the bytes of the lump after the fields of the texture, where its patches are
    */
    static DoomTextureDefinition importTexture(PersistenceElement &in, int room, bool strife,
                                               const DoomPatchNames &patchNames);

    /**
    The patches of a texture. Each one is read here, inside its label, whose text is its name and its place
    */
    static java::ArrayList<DoomPatchPlacement> importPlacements(PersistenceElement &in, int patchCount, bool strife,
                                                                const DoomPatchNames &patchNames);

  public:
    /**
    The table of PNAMES, field by field; throws java::IOException for a lump that has not the names that it counts
    */
    static DoomPatchNames importPatchNames(PersistenceElement &in, int length);

    /**
    The textures of a lump, field by field
    @param patchNames the table of PNAMES, which gives the names of the patches
    */
    static java::ArrayList<DoomTextureDefinition> importTextureDefinitions(PersistenceElement &in, int length,
                                                                           const DoomPatchNames &patchNames);
};

#endif
