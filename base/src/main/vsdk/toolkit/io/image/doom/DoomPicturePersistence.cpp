#include "vsdk/toolkit/io/image/doom/DoomLumpBytes.h"
#include "vsdk/toolkit/io/image/doom/DoomPicturePersistence.h"

constexpr int DoomPicturePersistence::FLAT_WIDTH;
constexpr int DoomPicturePersistence::MAXIMUM_SIZE;

DoomPicture DoomPicturePersistence::importPicture(PersistenceElement &in, int length)
{
    const DoomLumpBytes lump(in, length, "DoomPicturePersistence", "vsdk.toolkit.media.doom.DoomPicture", "picture");
    const int width = lump.readShort(0);
    const int height = lump.readShort(2);
    if (width <= 0 || height <= 0 || width > MAXIMUM_SIZE || height > MAXIMUM_SIZE)
    {
        lump.fail("the size of the picture is not valid");
    }
    java::ArrayList<unsigned char> indexes;
    java::ArrayList<unsigned char> opaque;
    for (int i = 0; i < width * height; i++)
    {
        indexes.add(0);
        opaque.add(0);
    }
    for (int x = 0; x < width; x++)
    {
        int position = lump.readInt(8 + 4 * x);
        for (int row = lump.readUnsignedByte(position); row != 0xff; row = lump.readUnsignedByte(position))
        {
            const int count = lump.readUnsignedByte(position + 1);
            for (int i = 0; i < count; i++)
            {
                const int y = row + i;
                if (y < height)
                {
                    indexes.set(y * width + x, static_cast<unsigned char>(lump.readUnsignedByte(position + 3 + i)));
                    opaque.set(y * width + x, 1);
                }
            }
            position += count + 4;
        }
    }
    return DoomPicture(width, height, lump.readShort(4), lump.readShort(6), indexes, opaque);
}

DoomPicture DoomPicturePersistence::importFlat(PersistenceElement &in, int length)
{
    const DoomLumpBytes lump(in, length, "DoomPicturePersistence", "vsdk.toolkit.media.doom.DoomPicture", "flat");
    const int height = lump.size() / FLAT_WIDTH;
    if (height == 0)
    {
        lump.fail("the flat has no rows");
    }
    java::ArrayList<unsigned char> indexes;
    java::ArrayList<unsigned char> opaque;
    for (int i = 0; i < FLAT_WIDTH * height; i++)
    {
        indexes.add(static_cast<unsigned char>(lump.readUnsignedByte(i)));
        opaque.add(1);
    }
    return DoomPicture(FLAT_WIDTH, height, 0, 0, indexes, opaque);
}
