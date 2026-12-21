#include "vsdk/toolkit/io/image/doom/DoomLumpBytes.h"
#include "vsdk/toolkit/io/image/doom/DoomTextScreenPersistence.h"
#include "vsdk/toolkit/media/doom/DoomTextScreen.h"

constexpr int DoomTextScreenPersistence::SIZE;

DoomTextScreen *DoomTextScreenPersistence::importTextScreen(PersistenceElement &in, int length)
{
    const DoomLumpBytes lump(in, length, "DoomTextScreenPersistence", "vsdk.toolkit.media.doom.DoomTextScreen",
                             "textScreen");
    if (lump.size() < SIZE)
    {
        lump.fail("shorter than a screen");
    }
    java::ArrayList<unsigned char> cells;
    for (int i = 0; i < SIZE; i++)
    {
        cells.add(static_cast<unsigned char>(lump.readUnsignedByte(i)));
    }
    return new DoomTextScreen(cells);
}
