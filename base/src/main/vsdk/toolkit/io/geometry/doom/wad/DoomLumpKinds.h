#ifndef __VSDK_DOOM_LUMP_KINDS__
#define __VSDK_DOOM_LUMP_KINDS__

#include "java/lang/String.h"
#include "java/util/ArrayList.txx"

class WadDirectory;

/**
What each lump of a WAD of Doom holds, from its name and its place in the directory, so that each one is read by its
reader: the maps (a lump named as the map, then the lumps of the map), the flats, sprites and patches of walls
between their markers (F_START and F_END, S_START and S_END, P_START and P_END, and the ones inside them as F1_START),
and the other lumps by their names: the ones that start with STCFN are the characters of the font of the messages, the
other ones that start with ST the pictures of the HUD (the status bar with its digits, keys and faces), and the ones
that start with M_, WI, END (but ENDOOM, a screen of text), AMMNUM or BRDR those of the GUI (the menus, the screens
between two maps, the ones of the end of the game, the small digits of the ammunition, and the border of the view when
it is smaller than the screen), and so are the title and the other screens of the game (GUI_SCREEN_NAMES). Any other
lump is taken as a picture too, in the format of the patches.
*/
class DoomLumpKinds
{
  public:
    static constexpr int MARKER = 0;
    static constexpr int MAP = 1;
    static constexpr int MAP_DATA = 2;
    static constexpr int PALETTE = 3;
    static constexpr int COLOR_MAPS = 4;
    static constexpr int TEXT_SCREEN = 5;
    static constexpr int TEXTURE_DEFINITIONS = 6;
    static constexpr int PATCH_NAMES = 7;
    static constexpr int FLAT = 8;
    static constexpr int SPRITE = 9;
    static constexpr int WALL_PATCH = 10;
    static constexpr int PICTURE = 11;
    static constexpr int SOUND = 12;
    static constexpr int PC_SPEAKER_SOUND = 13;
    static constexpr int MUSIC = 14;
    static constexpr int DEMO = 15;
    static constexpr int INSTRUMENT_BANK = 16;
    static constexpr int GUS_PATCHES = 17;
    static constexpr int HUD_PICTURE = 18;
    static constexpr int GUI_PICTURE = 19;
    static constexpr int FONT_PICTURE = 20;
    static constexpr int KINDS = 21;

  private:
    /// The lumps that follow the lump of a map
    static constexpr int MAP_DATA_COUNT = 10;
    static constexpr const char *MAP_DATA_NAMES[MAP_DATA_COUNT] = {
        "THINGS", "LINEDEFS", "SIDEDEFS", "VERTEXES", "SEGS", "SSECTORS", "NODES", "SECTORS", "REJECT", "BLOCKMAP"
    };
    /// The pictures of the whole screen that belong to the GUI
    static constexpr int GUI_SCREEN_COUNT = 7;
    static constexpr const char *GUI_SCREEN_NAMES[GUI_SCREEN_COUNT] = {
        "TITLEPIC", "CREDIT", "HELP1", "INTERPIC", "VICTORY2", "PFUB1", "PFUB2"
    };
    static constexpr const char *KIND_NAMES[KINDS] = {
        "marker", "map", "mapData", "palette", "colorMaps", "textScreen", "textureDefinitions", "patchNames", "flat",
        "sprite", "wallPatch", "picture", "sound", "pcSpeakerSound", "music", "demo", "instrumentBank", "gusPatches",
        "hudPicture", "guiPicture", "fontPicture"
    };

    static bool isMapName(const java::String &name);
    static bool isMapData(const java::String &name);
    static bool isDigit(char c);
    static int kindByName(const java::String &name);

  public:
    /**
    The kind of each lump of the directory, in its order
    */
    static java::ArrayList<int> classify(const WadDirectory &directory);

    /**
    The name of a kind, as "flat" or "pcSpeakerSound"
    */
    static java::String getName(int kind);
};

#endif
