#include "vsdk/toolkit/io/image/doom/DoomTextureCompositionPersistence.h"

#include "java/io/IOException.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/PersistenceElement.h"
#include "vsdk/toolkit/io/geometry/doom/wad/WadDirectory.h"
#include "vsdk/toolkit/io/image/doom/DoomPicturePersistence.h"
#include "vsdk/toolkit/io/image/doom/DoomTextureDefinitionPersistence.h"
#include "vsdk/toolkit/media/doom/DoomTextureComposition.h"

int DoomTextureCompositionPersistence::seekLump(PersistenceElement &wad, const WadDirectory &directory,
                                                const java::String &name)
{
    const int lump = directory.findLump(name);
    if (lump < 0)
    {
        throw java::IOException(java::String("DoomTextureCompositionPersistence: the WAD has no lump ") + name);
    }
    if (wad.seek(directory.getLump(lump).getPosition()) != PERSISTENCE_OK)
    {
        throw java::IOException(java::String("DoomTextureCompositionPersistence: can not seek the lump ") + name);
    }
    return directory.getLump(lump).getSize();
}

DoomTextureComposition *DoomTextureCompositionPersistence::importComposition(PersistenceElement &wad,
                                                                             const WadDirectory &directory,
                                                                             const java::String &lump, int texture)
{
    const int namesSize = seekLump(wad, directory, "PNAMES");
    const DoomPatchNames patchNames = DoomTextureDefinitionPersistence::importPatchNames(wad, namesSize);
    const int texturesSize = seekLump(wad, directory, lump);
    const java::ArrayList<DoomTextureDefinition> definitions =
        DoomTextureDefinitionPersistence::importTextureDefinitions(wad, texturesSize, patchNames);
    if (texture < 0 || texture >= definitions.size())
    {
        throw java::IOException(java::String("DoomTextureCompositionPersistence: ") + lump + " has no texture " +
                                java::String::valueOf(texture));
    }
    const DoomTextureDefinition &definition = definitions.get(texture);
    java::ArrayList<DoomPicture> pictures;
    for (int p = 0; p < definition.getPatches().size(); p++)
    {
        const java::String &name = definition.getPatches().get(p).getPatchName();
        int read = 0;
        while (read < p && !definition.getPatches().get(read).getPatchName().equalsIgnoreCase(name))
        {
            read++;
        }
        DoomPicture picture;
        if (read < p)
        {
            picture = pictures.get(read);
        }
        else if (directory.findLump(name) >= 0)
        {
            const int size = seekLump(wad, directory, name);
            picture = DoomPicturePersistence::importPicture(wad, size);
        }
        pictures.add(picture);
    }
    return new DoomTextureComposition(lump, texture, definition, pictures);
}
