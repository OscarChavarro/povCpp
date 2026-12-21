#include "vsdk/toolkit/io/geometry/doom/wad/DoomLumpKinds.h"
#include "vsdk/toolkit/io/geometry/doom/wad/WadDirectory.h"

constexpr int DoomLumpKinds::MARKER;
constexpr int DoomLumpKinds::MAP;
constexpr int DoomLumpKinds::MAP_DATA;
constexpr int DoomLumpKinds::PALETTE;
constexpr int DoomLumpKinds::COLOR_MAPS;
constexpr int DoomLumpKinds::TEXT_SCREEN;
constexpr int DoomLumpKinds::TEXTURE_DEFINITIONS;
constexpr int DoomLumpKinds::PATCH_NAMES;
constexpr int DoomLumpKinds::FLAT;
constexpr int DoomLumpKinds::SPRITE;
constexpr int DoomLumpKinds::WALL_PATCH;
constexpr int DoomLumpKinds::PICTURE;
constexpr int DoomLumpKinds::SOUND;
constexpr int DoomLumpKinds::PC_SPEAKER_SOUND;
constexpr int DoomLumpKinds::MUSIC;
constexpr int DoomLumpKinds::DEMO;
constexpr int DoomLumpKinds::INSTRUMENT_BANK;
constexpr int DoomLumpKinds::GUS_PATCHES;
constexpr int DoomLumpKinds::HUD_PICTURE;
constexpr int DoomLumpKinds::GUI_PICTURE;
constexpr int DoomLumpKinds::FONT_PICTURE;
constexpr int DoomLumpKinds::KINDS;
constexpr int DoomLumpKinds::MAP_DATA_COUNT;
constexpr const char *DoomLumpKinds::MAP_DATA_NAMES[MAP_DATA_COUNT];
constexpr int DoomLumpKinds::GUI_SCREEN_COUNT;
constexpr const char *DoomLumpKinds::GUI_SCREEN_NAMES[GUI_SCREEN_COUNT];
constexpr const char *DoomLumpKinds::KIND_NAMES[KINDS];

bool DoomLumpKinds::isDigit(char c)
{
    return c >= '0' && c <= '9';
}

/**
ExMy of Doom and MAPxx of Doom II
*/
bool DoomLumpKinds::isMapName(const java::String &name)
{
    if (name.length() == 4 && name.charAt(0) == 'E' && name.charAt(2) == 'M')
    {
        return isDigit(name.charAt(1)) && isDigit(name.charAt(3));
    }
    return name.length() == 5 && name.startsWith("MAP") && isDigit(name.charAt(3)) && isDigit(name.charAt(4));
}

/**
The lumps that follow the lump of a map
*/
bool DoomLumpKinds::isMapData(const java::String &name)
{
    for (int i = 0; i < MAP_DATA_COUNT; i++)
    {
        if (name.equals(MAP_DATA_NAMES[i]))
        {
            return true;
        }
    }
    return false;
}

/**
The kind of a lump outside the markers and the maps
*/
int DoomLumpKinds::kindByName(const java::String &name)
{
    if (name.equals("PLAYPAL"))
    {
        return PALETTE;
    }
    if (name.equals("COLORMAP"))
    {
        return COLOR_MAPS;
    }
    if (name.equals("ENDOOM"))
    {
        return TEXT_SCREEN;
    }
    if (name.equals("TEXTURE1") || name.equals("TEXTURE2"))
    {
        return TEXTURE_DEFINITIONS;
    }
    if (name.equals("PNAMES"))
    {
        return PATCH_NAMES;
    }
    if (name.equals("GENMIDI"))
    {
        return INSTRUMENT_BANK;
    }
    if (name.equals("DMXGUS") || name.equals("DMXGUSC"))
    {
        return GUS_PATCHES;
    }
    if (name.startsWith("DEMO"))
    {
        return DEMO;
    }
    if (name.startsWith("DS"))
    {
        return SOUND;
    }
    if (name.startsWith("DP"))
    {
        return PC_SPEAKER_SOUND;
    }
    if (name.startsWith("D_"))
    {
        return MUSIC;
    }
    if (name.startsWith("STCFN"))
    {
        return FONT_PICTURE;
    }
    if (name.startsWith("ST"))
    {
        return HUD_PICTURE;
    }
    if (name.startsWith("M_") || name.startsWith("WI") || name.startsWith("END") || name.startsWith("AMMNUM") ||
        name.startsWith("BRDR"))
    {
        return GUI_PICTURE;
    }
    for (int i = 0; i < GUI_SCREEN_COUNT; i++)
    {
        if (name.equals(GUI_SCREEN_NAMES[i]))
        {
            return GUI_PICTURE;
        }
    }
    return PICTURE;
}

java::ArrayList<int> DoomLumpKinds::classify(const WadDirectory &directory)
{
    java::ArrayList<int> kinds;
    // The kind of the lumps between markers, and how many markers are open
    int sectionKind = PICTURE;
    int open = 0;
    bool inMap = false;

    for (int i = 0; i < directory.getLumpCount(); i++)
    {
        const java::String &name = directory.getLump(i).getName();
        if (name.endsWith("_START"))
        {
            const char section = name.charAt(0);
            if (open == 0)
            {
                sectionKind = section == 'F' ? FLAT : section == 'S' ? SPRITE
                                                  : section == 'P'   ? WALL_PATCH
                                                                     : PICTURE;
            }
            open++;
            inMap = false;
            kinds.add(MARKER);
        }
        else if (name.endsWith("_END"))
        {
            open = open > 0 ? open - 1 : 0;
            kinds.add(MARKER);
        }
        else if (open > 0)
        {
            kinds.add(sectionKind);
        }
        else if (isMapName(name))
        {
            inMap = true;
            kinds.add(MAP);
        }
        else if (inMap && isMapData(name))
        {
            kinds.add(MAP_DATA);
        }
        else
        {
            inMap = false;
            kinds.add(kindByName(name));
        }
    }
    return kinds;
}

java::String DoomLumpKinds::getName(int kind)
{
    return kind >= 0 && kind < KINDS ? java::String(KIND_NAMES[kind]) : java::String("unknown");
}
