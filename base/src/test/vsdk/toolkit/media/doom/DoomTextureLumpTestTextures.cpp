#include "vsdk/toolkit/media/doom/DoomTextureLumpTestTextures.h"

#include "java/lang/String.h"
#include "java/util/ArrayList.txx"

DoomPicture DoomTextureLumpTestTextures::pictureOf(int width, int height)
{
    return pictureOf(width, height, 0, 0);
}

DoomPicture DoomTextureLumpTestTextures::pictureOf(int width, int height, int leftOffset, int topOffset)
{
    java::ArrayList<unsigned char> indexes;
    java::ArrayList<unsigned char> opaque;
    for (int i = 0; i < width * height; i++)
    {
        indexes.add(0);
        opaque.add(1);
    }
    return DoomPicture(width, height, leftOffset, topOffset, indexes, opaque);
}

DoomTextureLump DoomTextureLumpTestTextures::animatedFlat()
{
    java::ArrayList<java::String> names;
    java::ArrayList<DoomPicture> frames;
    for (int i = 1; i <= 3; i++)
    {
        names.add(java::String("NUKAGE") + java::String::valueOf(i));
        frames.add(pictureOf(4, 4));
    }
    return DoomTextureLump("NUKAGE2", DoomTextureLump::FLAT, 4096, "NUKAGE", names, java::ArrayList<java::String>(),
                           frames, 1);
}

DoomTextureLump DoomTextureLumpTestTextures::animatedWallPatch()
{
    java::ArrayList<java::String> names;
    java::ArrayList<java::String> textures;
    java::ArrayList<DoomPicture> frames;
    for (int i = 1; i <= 3; i++)
    {
        names.add(java::String("WALL57_") + java::String::valueOf(i + 1));
        textures.add(java::String("SLADRIP") + java::String::valueOf(i));
        frames.add(pictureOf(2, 3));
    }
    return DoomTextureLump("WALL57_3", DoomTextureLump::WALL_PATCH, 1000, "SLADRIP", names, textures, frames, 1);
}

DoomTextureLump DoomTextureLumpTestTextures::stillWallPatch(int width, int height)
{
    java::ArrayList<java::String> names;
    names.add("DOOR2_1");
    java::ArrayList<DoomPicture> frames;
    frames.add(pictureOf(width, height));
    return DoomTextureLump("DOOR2_1", DoomTextureLump::WALL_PATCH, 4360, "", names, java::ArrayList<java::String>(),
                           frames, 0);
}

DoomTextureLump DoomTextureLumpTestTextures::animatedSprite()
{
    java::ArrayList<java::String> names;
    names.add("SARGA2A8");
    names.add("SARGE8");
    java::ArrayList<DoomPicture> frames;
    frames.add(pictureOf(4, 6, 1, 5));
    frames.add(pictureOf(2, 3, 1, 3));
    java::ArrayList<bool> mirrored;
    mirrored.add(true);
    mirrored.add(false);
    return DoomTextureLump("SARGE8", DoomTextureLump::SPRITE, 500, "SARG", names, java::ArrayList<java::String>(),
                           frames, 1, 8, mirrored);
}
