#include "vsdk/toolkit/io/image/doom/DoomTextureLumpPersistence.h"

#include "java/io/IOException.h"
#include "java/lang/String.h"
#include "java/util/HashMap.h"
#include "vsdk/toolkit/io/PersistenceElement.h"
#include "vsdk/toolkit/io/geometry/doom/wad/DoomLumpKinds.h"
#include "vsdk/toolkit/io/image/doom/DoomMapMediaPersistence.h"
#include "vsdk/toolkit/io/image/doom/DoomPicturePersistence.h"
#include "vsdk/toolkit/media/doom/DoomPatchPlacement.h"
#include "vsdk/toolkit/media/doom/DoomTextureLump.h"

constexpr int DoomTextureLumpPersistence::LETTERS;

int DoomTextureLumpPersistence::seekLump(PersistenceElement &wad, const WadDirectory &directory, int lump)
{
    if (wad.seek(directory.getLump(lump).getPosition()) != PERSISTENCE_OK)
    {
        throw java::IOException(java::String("DoomTextureLumpPersistence: can not seek the lump ") +
                                directory.getLump(lump).getName());
    }
    return directory.getLump(lump).getSize();
}

DoomPicture DoomTextureLumpPersistence::importPicture(PersistenceElement &wad, const WadDirectory &directory,
                                                      int lump, bool flat)
{
    if (lump < 0)
    {
        return DoomPicture();
    }
    const int size = seekLump(wad, directory, lump);
    return flat ? DoomPicturePersistence::importFlat(wad, size) : DoomPicturePersistence::importPicture(wad, size);
}

DoomTextureLump *DoomTextureLumpPersistence::importTextureLump(PersistenceElement &wad, const WadDirectory &directory,
                                                               int lump)
{
    const java::ArrayList<int> kinds = DoomLumpKinds::classify(directory);
    const int kind = lump >= 0 && lump < kinds.size() ? kinds.get(lump) : DoomLumpKinds::MARKER;
    if (kind == DoomLumpKinds::FLAT)
    {
        return importFlat(wad, directory, kinds, lump);
    }
    if (kind == DoomLumpKinds::WALL_PATCH)
    {
        return importWallPatch(wad, directory, lump);
    }
    if (kind == DoomLumpKinds::SPRITE)
    {
        return importSprite(wad, directory, kinds, lump);
    }
    if (kind == DoomLumpKinds::HUD_PICTURE)
    {
        return importStillTexture(wad, directory, lump, DoomTextureLump::HUD);
    }
    if (kind == DoomLumpKinds::GUI_PICTURE)
    {
        return importStillTexture(wad, directory, lump, DoomTextureLump::GUI);
    }
    if (kind == DoomLumpKinds::FONT_PICTURE)
    {
        return importStillTexture(wad, directory, lump, DoomTextureLump::FONT);
    }
    throw java::IOException(java::String("DoomTextureLumpPersistence: lump ") +
                            java::String::valueOf(static_cast<long>(lump)) +
                            " is not a picture of a texture, a sprite, the HUD, the GUI or a font");
}

DoomTextureLump *DoomTextureLumpPersistence::importStillTexture(PersistenceElement &wad,
                                                                const WadDirectory &directory, int lump, int kind)
{
    const java::String name = directory.getLump(lump).getName();
    java::ArrayList<java::String> names;
    names.add(name);
    java::ArrayList<DoomPicture> frames;
    frames.add(importPicture(wad, directory, lump, kind == DoomTextureLump::FLAT));
    return new DoomTextureLump(name, kind, directory.getLump(lump).getSize(), "", names,
                               java::ArrayList<java::String>(), frames, 0);
}

DoomTextureLump *DoomTextureLumpPersistence::importFlat(PersistenceElement &wad, const WadDirectory &directory,
                                                        const java::ArrayList<int> &kinds, int lump)
{
    const java::String name = directory.getLump(lump).getName();
    const java::HashMap<java::String, int> flatIndex = DoomMapMediaPersistence::indexFlats(directory);
    java::ArrayList<java::String> names;
    java::ArrayList<DoomPicture> frames;
    const DoomPictureAnimationRange *ranges = DoomPictureAnimationRangeUtil::values();
    for (int r = 0; r < DoomPictureAnimationRangeUtil::COUNT; r++)
    {
        const DoomPictureAnimationRange range = ranges[r];
        const int first = flatIndex.getOrDefault(DoomPictureAnimationRangeUtil::getFirstName(range), -1);
        const int last = flatIndex.getOrDefault(DoomPictureAnimationRangeUtil::getLastName(range), -1);
        if (!DoomPictureAnimationRangeUtil::isFlat(range) || first < 0 || last <= first || lump < first ||
            lump > last)
        {
            continue;
        }
        int own = 0;
        for (int i = first; i <= last; i++)
        {
            if (kinds.get(i) != DoomLumpKinds::FLAT)
            {
                continue;
            }
            if (i == lump)
            {
                own = frames.size();
            }
            names.add(directory.getLump(i).getName());
            frames.add(importPicture(wad, directory, i, true));
        }
        return new DoomTextureLump(name, DoomTextureLump::FLAT, directory.getLump(lump).getSize(),
                                   DoomPictureAnimationRangeUtil::name(range), names,
                                   java::ArrayList<java::String>(), frames, own);
    }
    return importStillTexture(wad, directory, lump, DoomTextureLump::FLAT);
}

DoomTextureLump *DoomTextureLumpPersistence::importWallPatch(PersistenceElement &wad, const WadDirectory &directory,
                                                             int lump)
{
    const java::String name = directory.getLump(lump).getName();
    const java::ArrayList<DoomTextureDefinition> definitions =
        DoomMapMediaPersistence::importDefinitions(wad, directory);
    java::HashMap<java::String, int> places;
    for (int i = 0; i < definitions.size(); i++)
    {
        const java::String definitionName = definitions.get(i).getName().toUpperCase();
        if (!places.containsKey(definitionName))
        {
            places.put(definitionName, i);
        }
    }
    const DoomPictureAnimationRange *ranges = DoomPictureAnimationRangeUtil::values();
    for (int r = 0; r < DoomPictureAnimationRangeUtil::COUNT; r++)
    {
        const DoomPictureAnimationRange range = ranges[r];
        const int first = places.getOrDefault(DoomPictureAnimationRangeUtil::getFirstName(range), -1);
        const int last = places.getOrDefault(DoomPictureAnimationRangeUtil::getLastName(range), -1);
        if (DoomPictureAnimationRangeUtil::isFlat(range) || first < 0 || last <= first)
        {
            continue;
        }
        for (int i = first; i <= last; i++)
        {
            const java::ArrayList<DoomPatchPlacement> &patches = definitions.get(i).getPatches();
            for (int p = 0; p < patches.size(); p++)
            {
                if (patches.get(p).getPatchName().equalsIgnoreCase(name))
                {
                    return importWallAnimation(wad, directory, lump, range, definitions, first, last, i - first, p);
                }
            }
        }
    }
    return importStillTexture(wad, directory, lump, DoomTextureLump::WALL_PATCH);
}

DoomTextureLump *DoomTextureLumpPersistence::importWallAnimation(
    PersistenceElement &wad, const WadDirectory &directory, int lump, DoomPictureAnimationRange range,
    const java::ArrayList<DoomTextureDefinition> &definitions, int first, int last, int own, int place)
{
    java::ArrayList<java::String> names;
    java::ArrayList<java::String> textures;
    java::ArrayList<DoomPicture> frames;
    for (int i = first; i <= last; i++)
    {
        const java::ArrayList<DoomPatchPlacement> &patches = definitions.get(i).getPatches();
        const java::String patchName = place < patches.size() ? patches.get(place).getPatchName() : java::String("");
        names.add(patchName);
        textures.add(definitions.get(i).getName());
        const int frameLump = i - first == own ? lump : patchName.isEmpty() ? -1 : directory.findLump(patchName);
        frames.add(importPicture(wad, directory, frameLump, false));
    }
    return new DoomTextureLump(directory.getLump(lump).getName(), DoomTextureLump::WALL_PATCH,
                               directory.getLump(lump).getSize(), DoomPictureAnimationRangeUtil::name(range), names,
                               textures, frames, own);
}

int DoomTextureLumpPersistence::angleAt(const java::String &name, int place)
{
    if (name.length() <= place + 1)
    {
        return -1;
    }
    const char digit = name.charAt(place + 1);
    return digit >= '0' && digit <= '8' ? digit - '0' : -1;
}

DoomTextureLump *DoomTextureLumpPersistence::importSprite(PersistenceElement &wad, const WadDirectory &directory,
                                                          const java::ArrayList<int> &kinds, int lump)
{
    const java::String name = directory.getLump(lump).getName();
    const int size = directory.getLump(lump).getSize();
    const int ownAngle = angleAt(name, 4);
    java::ArrayList<java::String> names;
    java::ArrayList<DoomPicture> frames;
    java::ArrayList<bool> framesMirrored;
    if (name.length() < 6 || ownAngle < 0)
    {
        names.add(name);
        frames.add(importPicture(wad, directory, lump, false));
        framesMirrored.add(false);
        return new DoomTextureLump(name, DoomTextureLump::SPRITE, size, "", names, java::ArrayList<java::String>(),
                                   frames, 0, 0, framesMirrored);
    }
    const java::String sprite = name.substring(0, 4);
    const int angle = ownAngle == 0 ? 1 : ownAngle;
    // For each letter, the lump drawn from the angle, or -1, and whether it is the second picture of its name
    int chosenLumps[LETTERS];
    bool chosenMirrors[LETTERS];
    for (int letter = 0; letter < LETTERS; letter++)
    {
        chosenLumps[letter] = -1;
        chosenMirrors[letter] = false;
    }
    for (int i = 0; i < directory.getLumpCount(); i++)
    {
        const java::String other = directory.getLump(i).getName();
        if (kinds.get(i) != DoomLumpKinds::SPRITE || other.length() < 6 || !other.startsWith(sprite.c_str()))
        {
            continue;
        }
        for (int place = 4; place + 1 < other.length() && place <= 6; place += 2)
        {
            const int otherAngle = angleAt(other, place);
            if (otherAngle == 0 || otherAngle == angle)
            {
                const int letter = static_cast<unsigned char>(other.charAt(place));
                chosenLumps[letter] = i;
                chosenMirrors[letter] = place == 6;
            }
        }
    }
    const int ownLetter = static_cast<unsigned char>(name.charAt(4));
    chosenLumps[ownLetter] = lump;
    chosenMirrors[ownLetter] = false;
    int own = 0;
    for (int letter = 0; letter < LETTERS; letter++)
    {
        const int frameLump = chosenLumps[letter];
        const bool mirror = chosenMirrors[letter];
        if (frameLump < 0)
        {
            continue;
        }
        if (frameLump == lump && !mirror)
        {
            own = static_cast<int>(frames.size());
        }
        names.add(directory.getLump(frameLump).getName());
        const DoomPicture picture = importPicture(wad, directory, frameLump, false);
        frames.add(mirror ? mirrored(picture) : picture);
        framesMirrored.add(mirror);
    }
    return new DoomTextureLump(name, DoomTextureLump::SPRITE, size, sprite, names, java::ArrayList<java::String>(),
                               frames, own, angle, framesMirrored);
}

DoomPicture DoomTextureLumpPersistence::mirrored(const DoomPicture &picture)
{
    const int width = picture.getWidth();
    const int height = picture.getHeight();
    java::ArrayList<unsigned char> indexes;
    java::ArrayList<unsigned char> opaque;
    for (int y = 0; y < height; y++)
    {
        for (int x = width - 1; x >= 0; x--)
        {
            indexes.add(static_cast<unsigned char>(picture.getIndex(x, y)));
            opaque.add(picture.isOpaque(x, y) ? 1 : 0);
        }
    }
    return DoomPicture(width, height, width - picture.getLeftOffset(), picture.getTopOffset(), indexes, opaque);
}
