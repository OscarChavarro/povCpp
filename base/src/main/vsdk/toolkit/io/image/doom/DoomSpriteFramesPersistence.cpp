#include "java/io/IOException.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/PersistenceElement.h"
#include "vsdk/toolkit/io/image/doom/DoomPicturePersistence.h"
#include "vsdk/toolkit/io/image/doom/DoomSpriteFramesPersistence.h"

DoomSpriteFrames *DoomSpriteFramesPersistence::importSpriteFrames(PersistenceElement &wad,
                                                                  const WadDirectory &directory,
                                                                  const java::ArrayList<java::String> &sprites)
{
    java::ArrayList<java::String> names;
    java::ArrayList<int> lumps;
    bool inside = false;
    for (int i = 0; i < directory.getLumpCount(); i++)
    {
        const java::String name = directory.getLump(i).getName().toUpperCase();
        if (name.equals("S_START") || name.equals("SS_START"))
        {
            inside = true;
            continue;
        }
        if (name.equals("S_END") || name.equals("SS_END"))
        {
            inside = false;
            continue;
        }
        bool wanted = false;
        for (int k = 0; inside && !wanted && k < sprites.size(); k++)
        {
            wanted = name.startsWith(sprites.get(k).toUpperCase().c_str());
        }
        if (!wanted)
        {
            continue;
        }
        // The last lump of a name
        int known = -1;
        for (int k = 0; k < names.size() && known < 0; k++)
        {
            known = names.get(k).equals(name) ? k : -1;
        }
        if (known < 0)
        {
            names.add(name);
            lumps.add(i);
        }
        else
        {
            lumps.set(known, i);
        }
    }
    java::ArrayList<DoomPicture> pictures;
    for (int k = 0; k < lumps.size(); k++)
    {
        const WadLump &lump = directory.getLump(lumps.get(k));
        if (wad.seek(lump.getPosition()) != PERSISTENCE_OK)
        {
            throw java::IOException(java::String("DoomSpriteFramesPersistence: can not seek the lump ") +
                                    lump.getName());
        }
        pictures.add(DoomPicturePersistence::importPicture(wad, lump.getSize()));
    }
    return new DoomSpriteFrames(names, pictures);
}
