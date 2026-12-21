#ifndef __VSDK_DOOM_WAD_PERSISTENCE__
#define __VSDK_DOOM_WAD_PERSISTENCE__

#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/geometry/doom/wad/WadDirectory.h"

class DoomPatchNames;
class PersistenceElement;

/**
Reads a whole WAD file of the Doom engine: its header, the contents of every
lump with the reader of its kind (DoomLumpKinds), and its directory, so that
a MonitoredPersistenceElement describes all of its bytes.

Each lump is read inside a label named as the lump, whose type is the class
of what its reader gives (RGBColorPalette[] for PLAYPAL, DoomColorMaps), or
else the name of its kind ("map", "flat"...). A map is its marker and the lumps
that follow it, read with the readers of DoomMapPersistence; inside it,
LINEDEFS, SIDEDEFS, VERTEXES and SECTORS are grouped in a label named
Geometry, and SEGS, SSECTORS and NODES, the 2D BSP of the map (DoomBspTree),
in one named Bsp2D. SECTORS is read with the geometry, before the BSP that
is before it in the file, so the range of Geometry holds that of Bsp2D. PNAMES is read
before the other lumps, since the texture definitions name its patches.

The lumps of contents are put in folders by their kind, which the directory
tells without reading the maps: the maps in a label named Levels, the flats
(between F_START and F_END) in one named FlatTextures, and the patches of the
walls (between P_START and P_END), the pieces that TEXTURE1 and TEXTURE2 put
together into the textures of the walls, in one named WallTextures, the
sprites (between S_START and S_END) in one named Sprites, the pictures of the
HUD (ST*: the status bar, its digits, keys and faces) in one named HUD, the
characters of the font of the messages (STCFN*) in one named FONT, the
pictures of the GUI (the menus, M_*, the screens between two maps, WI*, and
the ones of the end of the game, END*, the digits of the ammunition, AMMNUM*,
the border of the view, BRDR*, the title, TITLEPIC, and the other screens,
CREDIT, HELP1, INTERPIC, VICTORY2, PFUB1 and PFUB2) and the screen of text that
the game leaves at its end (ENDOOM) in one named GUI, the demos in one named
Demos, the sounds, the digitized ones (DS*) and those of the PC speaker (DP*),
in one named Sounds, and the music (D_*), which is read as the events of MIDI,
in one named MIDI, and the tables that make the textures of the walls out of
their patches (TEXTURE1, TEXTURE2 and PNAMES), in one named Patches. The other
lumps are directly in contents.
The lumps of a folder are read one after the other, in the order of the
directory (PNAMES before the others), when the first of them comes, so a folder need not be contiguous in
the file: in DOOM.WAD the music (D_*) lies between runs of sounds, and the
GUI, from ENDOOM to the last WI*, holds the maps, the sounds and the HUD, which
holds the font, as Geometry holds Bsp2D.
Markers are not read, demos are read by DoomDemoPersistence, and a lump that its reader
refuses (a lump named as a picture that is not one, a map of Hexen) stays as
what was read of it. The header and the directory that can not be read
throw java::IOException.

C++ port of Java's `vsdk.toolkit.io.geometry.doom.DoomWadPersistence`.
C++ port notes: what the readers give is released at once, as only the
reading of the bytes matters here; `folderOf` gives an empty string where
Java gives null.
*/
class DoomWadPersistence
{
  private:
    static constexpr const char *CONTENTS_TYPE = "vsdk.toolkit.io.geometry.doom.wad.WadLump[]";
    static constexpr const char *DEMO_TYPE = "vsdk.toolkit.physics.doom.DoomDemo";
    static constexpr const char *PALETTES_TYPE = "vsdk.toolkit.media.RGBColorPalette[]";
    static constexpr const char *COLOR_MAPS_TYPE = "vsdk.toolkit.media.doom.DoomColorMaps";
    static constexpr const char *TEXT_SCREEN_TYPE = "vsdk.toolkit.media.doom.DoomTextScreen";
    static constexpr const char *GEOMETRY_TYPE = "mapGeometry";
    static constexpr const char *BSP_2D_TYPE = "vsdk.toolkit.environment.geometry.doom.DoomBspTree";
    static constexpr const char *LEVELS_TYPE = "maps";
    static constexpr const char *FLAT_TEXTURES_TYPE = "flats";
    static constexpr const char *WALL_TEXTURES_TYPE = "wallPatches";
    static constexpr const char *SPRITES_TYPE = "sprites";
    static constexpr const char *HUD_TYPE = "hudPictures";
    static constexpr const char *GUI_TYPE = "guiPictures";
    static constexpr const char *FONT_TYPE = "fontPictures";
    static constexpr const char *DEMOS_TYPE = "demos";
    static constexpr const char *SOUNDS_TYPE = "sounds";
    static constexpr const char *MIDI_TYPE = "songs";
    static constexpr const char *PATCHES_TYPE = "patchTables";
    static constexpr const char *PATCH_NAMES_TYPE = "vsdk.toolkit.media.doom.DoomPatchNames";
    static constexpr const char *TEXTURE_DEFINITIONS_TYPE = "vsdk.toolkit.media.doom.DoomTextureDefinition[]";
    static constexpr const char *MUSIC_TYPE = "vsdk.toolkit.media.music.MidiSequence";
    static constexpr const char *INSTRUMENT_BANK_TYPE = "vsdk.toolkit.media.music.synthesis.FmInstrumentBank";

    DoomWadPersistence();

    /**
    C++ port note: the seek of the element, which throws java::IOException
    when it fails, as the Java element does
    */
    static void seek(PersistenceElement &wad, int position);
    /**
    The lumps of the folder of the lump that is at a place of the order, from it, each one inside a label named
    as the lump
    */
    static void importFolder(PersistenceElement &wad, const WadDirectory &directory,
                             const java::ArrayList<int> &kinds, const java::ArrayList<int> &order, int first,
                             DoomPatchNames &patchNames);

    /**
    Whether a lump is read: markers, the lumps of a map (read with its marker)
    and empty lumps are not
    */
    static bool isRead(const WadDirectory &directory, const java::ArrayList<int> &kinds, int index);

    /**
    The folder of contents where the lumps of a kind are put, or an empty
    string for the lumps that are directly in contents
    */
    static java::String folderOf(int kind);

    /**
    The type of the label of the folder of a kind: what its lumps are
    */
    static java::String folderType(int kind);

    /**
    The contents of a lump; a lump that its reader refuses stays as what was
    read of it
    */
    static void tryImportLump(PersistenceElement &wad, const WadDirectory &directory, int index, int kind,
                              DoomPatchNames &patchNames);

    /**
    The type of the label of a lump: the class of what its reader gives, or the name of its kind
    */
    static java::String labelType(int kind);

    /**
    The contents of a lump, with the reader of its kind
    */
    static void importLump(PersistenceElement &wad, const WadDirectory &directory, int index, int kind,
                           DoomPatchNames &patchNames);

    /**
    Seeks the lump that is at a distance from the marker of a map, and gives its size
    */
    static int seekMapLump(PersistenceElement &wad, const WadDirectory &directory, int marker, int distance);

    /**
    The lumps of the map of a marker, in the order of the file
    */
    static void importMapLumps(PersistenceElement &wad, const WadDirectory &directory, int marker);

  public:
    static constexpr const char *GEOMETRY = "Geometry";
    static constexpr const char *BSP_2D = "Bsp2D";
    static constexpr const char *LEVELS = "Levels";
    static constexpr const char *FLAT_TEXTURES = "FlatTextures";
    static constexpr const char *WALL_TEXTURES = "WallTextures";
    static constexpr const char *SPRITES = "Sprites";
    static constexpr const char *HUD = "HUD";
    static constexpr const char *GUI = "GUI";
    static constexpr const char *FONT = "FONT";
    static constexpr const char *DEMOS = "Demos";
    static constexpr const char *SOUNDS = "Sounds";
    static constexpr const char *MIDI = "MIDI";
    static constexpr const char *PATCHES = "Patches";

    /**
    Reads the file and returns its directory
    */
    static WadDirectory importWad(PersistenceElement &wad);
};

#endif
