#include "java/io/IOException.h"
#include "vsdk/toolkit/io/PersistenceElement.h"
#include "vsdk/toolkit/io/image/doom/DoomPalettePersistence.h"
#include "vsdk/toolkit/media/RGBColorPalette.h"

constexpr int DoomPalettePersistence::COLORS;
constexpr int DoomPalettePersistence::PALETTE_SIZE;
constexpr const char *DoomPalettePersistence::PALETTES_TYPE;
constexpr const char *DoomPalettePersistence::PALETTE_TYPE;
constexpr const char *DoomPalettePersistence::COLOR_TYPE;

RGBColorPalette *DoomPalettePersistence::importPalette(PersistenceElement &in, int length)
{
    if (length < PALETTE_SIZE)
    {
        throw java::IOException("DoomPalettePersistence: the lump is shorter than a palette");
    }
    // A new palette has 256 gray levels
    RGBColorPalette *palette = new RGBColorPalette();
    palette->init(COLORS);
    PersistenceLabel *label = in.startLabel(PALETTE_TYPE, "palette");
    int status = PERSISTENCE_OK;
    for (int i = 0; i < COLORS && status == PERSISTENCE_OK; i++)
    {
        PersistenceLabel *colorLabel = in.startLabel(COLOR_TYPE, "color");
        int red = 0;
        int green = 0;
        int blue = 0;
        status = in.readUInt8(&red);
        if (status == PERSISTENCE_OK)
        {
            status = in.readUInt8(&green);
        }
        if (status == PERSISTENCE_OK)
        {
            status = in.readUInt8(&blue);
        }
        in.endLabel(colorLabel);
        if (status == PERSISTENCE_OK)
        {
            palette->setColorAt(i, red / 255.0, green / 255.0, blue / 255.0);
        }
    }
    in.endLabel(label);
    if (status != PERSISTENCE_OK)
    {
        delete palette;
        throw java::IOException("DoomPalettePersistence: can not read the lump");
    }
    return palette;
}

java::ArrayList<RGBColorPalette *> DoomPalettePersistence::importPalettes(PersistenceElement &in, int length)
{
    const int count = length / PALETTE_SIZE;
    if (count <= 0)
    {
        throw java::IOException("DoomPalettePersistence: the lump is shorter than a palette");
    }
    java::ArrayList<RGBColorPalette *> palettes;
    PersistenceLabel *label = in.startLabel(PALETTES_TYPE, "palettes");
    try
    {
        for (int k = 0; k < count; k++)
        {
            palettes.add(importPalette(in, PALETTE_SIZE));
        }
    }
    catch (const java::IOException &)
    {
        in.endLabel(label);
        for (int k = 0; k < palettes.size(); k++)
        {
            delete palettes.get(k);
        }
        throw;
    }
    in.endLabel(label);
    return palettes;
}
