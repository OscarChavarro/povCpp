#ifndef __DOOM_VIEWER_ELEMENT_PATH__
#define __DOOM_VIEWER_ELEMENT_PATH__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerBlockGridSelection.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerColorMapSelection.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerDemoSelection.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerInstrumentSelection.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerLeafSelection.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerLineSegmentSelection.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerLineSelection.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerLineSideSelection.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerMusicSelection.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerNodeSelection.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerPaletteSelection.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerSectorSelection.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerTextureSelection.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerThingSelection.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerVertexSelection.h"

/**
The element paths a viewer of the WAD files of the Doom engine understands
(see `GuiViewerController`), for the overlay that
`DoomWadPersistence::importWad` describes:

| Path (prefix) | Selection |
|---|---|
| `wad.contents.<lump>`, with type `RGBColorPalette[]` | the first palette of the lump |
| `wad.contents.<lump>.palette[k]` | the palette k of the lump |
| `wad.contents.<lump>.palette[k].color[i]` | the palette k, pointing to its color i |
| `wad.contents.<lump>`, with type `DoomColorMaps` | the first light map of the lump |
| `wad.contents.<lump>.colorMap[k]` | the light map k of the lump |
| `wad.contents.GUI.<lump>`, with type `DoomTextScreen` | the screen of text of the lump (ENDOOM) |
| `wad.contents.Demos.<lump>`, with type `DoomDemo` | the demo of the lump, playing (command -1) |
| `wad.contents.Demos.<lump>.commands`, with type `DoomTicCommand[]` | the demo of the lump, playing (command -1) |
| `wad.contents.Demos.<lump>.commands.command[k]` | the demo of the lump, stopped at its command k |
| `wad.contents.FlatTextures.<lump>` or deeper | the flat of the lump, in the HUD |
| `wad.contents.WallTextures.<lump>` or deeper | the patch of the walls of the lump, in the HUD |
| `wad.contents.Sprites.<lump>` or deeper | the sprite of the lump, in the HUD |
| `wad.contents.HUD.<lump>` or deeper | the picture of the HUD of the game of the lump, in the HUD |
| `wad.contents.GUI.<lump>`, any other type, or deeper | the picture of the GUI of the lump, in the HUD |
| `wad.contents.FONT.<lump>` or deeper | the character of the font of the messages of the lump, in the HUD |
| `wad.contents.Patches.<lump>` of TEXTURE1 or TEXTURE2, and its `offsets` and `textures` | the first wall texture of the lump, with its patches, in the HUD |
| `wad.contents.Patches.<lump>.textures.texture[k]` or deeper, and `wad.contents.Patches.<lump>.offsets.offset[k]` | the wall texture k of the lump, with its patches, in the HUD |
| `wad.contents.Patches.<lump>.textures.texture[k].patches.patch[p]` or deeper | the wall texture k of the lump, with its patch p highlighted |
| `wad.contents.GENMIDI`, and its `header`, `instruments` and `names` | the instruments of the lump (instrument -1) |
| `wad.contents.GENMIDI.instruments.instrument[k]` or deeper, and `wad.contents.GENMIDI.names.instrumentName[k]` | the instrument k of the lump |
| `wad.contents.GENMIDI.instruments.instrument[k].voices.voice[v]` | the voice v of the instrument k |
| `wad.contents.GENMIDI.instruments.instrument[k].voices.voice[v].modulator` (or `carrier`, `feedback`, `noteOffset`), or a register inside it | that part of the voice v of the instrument k |
| `wad.contents.Sounds.<lump>` or deeper | the sound of the lump, digitized (DS*) or of the PC speaker (DP*) |
| `wad.contents.MIDI.<lump>` or deeper | the music of the lump (D_*), no event of it (event -1) |
| `wad.contents.MIDI.<lump>.track.event[k]` or deeper | the event k of the music of the lump |
| `wad.contents.Levels.<map>.things`, with type `DoomMapThing[]` | all the things of the map (thing -1) |
| `wad.contents.Levels.<map>.things.thing[k]` | the thing k of the map |
| `wad.contents.Levels.<map>.Geometry.vertices`, with type `Vector2Di[]` | all the vertices of the map (vertex -1) |
| `wad.contents.Levels.<map>.Geometry.vertices.vertex[k]` | the vertex k of the map |
| `wad.contents.Levels.<map>.Geometry.lineDefs`, with type `DoomLine[]` | all the lines of the map (line -1) |
| `wad.contents.Levels.<map>.Geometry.lineDefs.lineDef[k]` | the line k of the map |
| `wad.contents.Levels.<map>.Geometry.sideDefs`, with type `DoomLineSide[]` | all the sides of the lines of the map (side -1) |
| `wad.contents.Levels.<map>.Geometry.sideDefs.sideDef[k]` | the side k of the lines of the map |
| `wad.contents.Levels.<map>.Geometry.sectors`, with type `DoomSector[]` | all the sectors of the map (sector -1) |
| `wad.contents.Levels.<map>.Geometry.sectors.sector[k]` | the sector k of the map |
| `wad.contents.Levels.<map>.Bsp2D.nodes`, with type `DoomBspNode[]` | all the nodes of the BSP of the map (node -1) |
| `wad.contents.Levels.<map>.Bsp2D.nodes.node[k]` | the node k of the BSP of the map |
| `wad.contents.Levels.<map>.Bsp2D.segs`, with type `DoomBspLineSegment[]` | all the line segments of the BSP of the map (line segment -1) |
| `wad.contents.Levels.<map>.Bsp2D.segs.seg[k]` | the line segment k of the BSP of the map |
| `wad.contents.Levels.<map>.Bsp2D.subSectors`, with type `DoomBspLeaf[]` | all the leaves of the BSP of the map (leaf -1) |
| `wad.contents.Levels.<map>.Bsp2D.subSectors.subSector[k]` | the leaf k of the BSP of the map |
| `wad.contents.Levels.<map>.reject`, with type `DoomSectorReachRejectionTable` | the REJECT matrix of the map, one element alone (its cell is chosen apart) |
| `wad.contents.Levels.<map>.blockMap`, with type `DoomLineBlockGrid`, and its `header`, `offsets` and `lists` | the whole BLOCKMAP of the map |
| `wad.contents.Levels.<map>.blockMap.offsets.offset[k]` | the block k of the BLOCKMAP of the map |
| `wad.contents.Levels.<map>.blockMap.lists.list[j]` | the list j of the BLOCKMAP of the map, with the blocks that point to it |
| `wad.contents.Levels.<map>.blockMap.lists.list[j].line[i]` | the list j, with its word i |

A path that goes deeper than a color (its `red`, `green` or `blue`) selects
that color, one deeper than a light map selects the map, one deeper than a
command of a demo selects the command, and one deeper than a thing, a vertex,
a line, a side, a sector, a node, a line segment or a leaf (its fields)
selects the thing, the vertex, the line, the side, the sector, the node, the
line segment or the leaf; any other
path selects nothing.
The maps are in the folder `Levels` of `contents`, the flats and the
patches of the walls in `FlatTextures` and `WallTextures`, the sprites in
`Sprites`, the pictures of the HUD in `HUD` and those of the GUI in `GUI`, with
the screen of text of the end (ENDOOM), the characters of the font of the
messages in `FONT`, the tables of the wall textures and of their patches in
`Patches`, the demos in `Demos`, the sounds in `Sounds`, and the
musics in `MIDI`
(`DoomWadPersistence`). lumpOf gives the lump of any path inside a lump, also
of one in a folder, so that a viewer may keep what it shows while the user
selects other elements of the same lump.

C++ port of Java's `vsdk.toolkit.gui.viewer.doom.DoomViewerElementPath`.
C++ port notes: the segments are matched by hand, not with
`java::util::regex`, which the minimalistic kernel does not have; the
selections are new objects owned by the caller, `textScreenOf`,
`textureLumpOf`, `sectorReachRejectionOf` and `lumpOf` give an empty string
where Java gives null, and `segmentsOfGroupedArray` an empty list.
*/
class DoomViewerElementPath {
public:
    static constexpr const char* ROOT = "wad";
    static constexpr const char* VERTEX_TYPE = "Vector2Di";
    static constexpr const char* LINE_TYPE = "DoomLine";
    static constexpr const char* LINE_SIDE_TYPE = "DoomLineSide";
    static constexpr const char* SECTOR_TYPE = "DoomSector";
    static constexpr const char* NODE_TYPE = "DoomBspNode";
    static constexpr const char* LEAF_TYPE = "DoomBspLeaf";
    static constexpr const char* LINE_SEGMENT_TYPE = "DoomBspLineSegment";
    static constexpr const char* MUSIC_EVENT_TYPE = "MidiEvent";
    static constexpr const char* INSTRUMENT_TYPE = "FmInstrument";

private:
    static constexpr const char* CONTENTS = "contents";
    static constexpr const char* LEVELS = "Levels";
    static constexpr const char* FLAT_TEXTURES = "FlatTextures";
    static constexpr const char* WALL_TEXTURES = "WallTextures";
    static constexpr const char* SPRITES = "Sprites";
    static constexpr const char* HUD = "HUD";
    static constexpr const char* GUI = "GUI";
    static constexpr const char* FONT = "FONT";
    static constexpr const char* PATCHES = "Patches";
    static constexpr const char* TEXTURES = "textures";
    static constexpr const char* TEXTURE_OFFSETS = "offsets";
    static constexpr const char* TEXTURE_PATCHES = "patches";
    static constexpr const char* DEMOS = "Demos";
    static constexpr const char* SOUNDS = "Sounds";
    static constexpr const char* MIDI = "MIDI";
    static constexpr const char* MUSIC_TRACK = "track";
    static constexpr const char* INSTRUMENT_BANK = "GENMIDI";
    static constexpr const char* INSTRUMENTS = "instruments";
    static constexpr const char* INSTRUMENT_NAMES = "names";
    static constexpr const char* VOICES = "voices";
    static constexpr const char* MODULATOR = "modulator";
    static constexpr const char* CARRIER = "carrier";
    static constexpr const char* FEEDBACK = "feedback";
    static constexpr const char* NOTE_OFFSET = "noteOffset";
    static constexpr const char* GEOMETRY = "Geometry";
    static constexpr const char* BSP_2D = "Bsp2D";
    static constexpr const char* PALETTES_TYPE = "RGBColorPalette[]";
    static constexpr const char* COLOR_MAPS_TYPE = "DoomColorMaps";
    static constexpr const char* TEXT_SCREEN_TYPE = "DoomTextScreen";
    static constexpr const char* DEMO_TYPE = "DoomDemo";
    static constexpr const char* COMMANDS = "commands";
    static constexpr const char* COMMANDS_TYPE = "DoomTicCommand[]";
    static constexpr const char* THINGS = "things";
    static constexpr const char* THINGS_TYPE = "DoomMapThing[]";
    static constexpr const char* VERTICES = "vertices";
    static constexpr const char* VERTICES_TYPE = "Vector2Di[]";
    static constexpr const char* LINES = "lineDefs";
    static constexpr const char* LINES_TYPE = "DoomLine[]";
    static constexpr const char* LINE_SIDES = "sideDefs";
    static constexpr const char* LINE_SIDES_TYPE = "DoomLineSide[]";
    static constexpr const char* SECTORS = "sectors";
    static constexpr const char* SECTORS_TYPE = "DoomSector[]";
    static constexpr const char* NODES = "nodes";
    static constexpr const char* NODES_TYPE = "DoomBspNode[]";
    static constexpr const char* LINE_SEGMENTS = "segs";
    static constexpr const char* LINE_SEGMENTS_TYPE = "DoomBspLineSegment[]";
    static constexpr const char* LEAVES = "subSectors";
    static constexpr const char* LEAVES_TYPE = "DoomBspLeaf[]";
    static constexpr const char* REJECT = "reject";
    static constexpr const char* REJECT_TYPE = "DoomSectorReachRejectionTable";
    static constexpr const char* BLOCK_MAP = "blockMap";
    static constexpr const char* BLOCK_MAP_TYPE = "DoomLineBlockGrid";
    static constexpr const char* BLOCK_MAP_HEADER = "header";
    static constexpr const char* BLOCK_MAP_OFFSETS = "offsets";
    static constexpr const char* BLOCK_MAP_LISTS = "lists";
    static constexpr int MAXIMUM_DIGITS = 9;

public:
    /**
    @param elementName an element path
    @param type the type of the element given by the host
    @return the palette the path names, owned by the caller, or nullptr
    when it names no palette
    */
    static DoomViewerPaletteSelection* paletteOf(
        const java::String& elementName, const java::String& type);

    /**
    @param elementName an element path
    @param type the type of the element given by the host
    @return the light map the path names, owned by the caller, or nullptr
    when it names no light map
    */
    static DoomViewerColorMapSelection* colorMapOf(
        const java::String& elementName, const java::String& type);

    /**
    @param elementName an element path
    @param type the type of the element given by the host
    @return the lump of the screen of text the path names
    (`wad.contents.GUI.<lump>`), or an empty string when it names no
    screen
    */
    static java::String textScreenOf(const java::String& elementName,
                                     const java::String& type);

    /**
    @param elementName an element path
    @return the lump of the texture the path names: a flat
    (`wad.contents.FlatTextures.<lump>`), a patch of the walls
    (`wad.contents.WallTextures.<lump>`), a sprite
    (`wad.contents.Sprites.<lump>`), a picture of the HUD or the GUI
    (`wad.contents.HUD.<lump>`, `wad.contents.GUI.<lump>`) or a character of
    the font of the messages (`wad.contents.FONT.<lump>`), or anything inside
    it; an empty string for any other path. The screen of text of the GUI has a path
    of these too: textScreenOf tells it by its type.
    */
    static java::String textureLumpOf(const java::String& elementName);

    /**
    @param elementName an element path
    @return the wall texture the path names, of the lump TEXTURE1 or TEXTURE2
    of the folder `Patches`, with the patch of it when the path names one, and
    the first one of the lump when it names none, owned by the caller; null
    for any other path
    */
    static DoomViewerTextureSelection* textureOf(
        const java::String& elementName);

    /**
    @param elementName an element path
    @return the lump of the sound the path names
    (`wad.contents.Sounds.<lump>`), digitized or of the PC speaker, or
    anything inside it; an empty string for any other path. A lump named with
    its index in the folder, as the hosts name the lumps of a folder where two
    have the same name (`wad.contents.Sounds.DSPISTOL[1]`), gives its name.
    */
    static java::String soundOf(const java::String& elementName);

    /**
    @param elementName an element path
    @return the music the path names (`wad.contents.MIDI.<lump>` or anything
    inside it), with the event of the lump when the path is inside one, owned
    by the caller; nullptr for any other path
    */
    static DoomViewerMusicSelection* musicOf(const java::String& elementName);

    /**
    The converse of musicOf, for a viewer that asks its host to select the
    event the user picked.
    @param musicPath the element path of the lump
    (DoomViewerMusicSelection::getPath)
    @param event the index of the event among the events of the lump
    @return the element path of the event, whose type is MUSIC_EVENT_TYPE
    */
    static java::String pathOfMusicEvent(const java::String& musicPath,
                                         int event);

    /**
    @param elementName an element path
    @return the instrument of the FM synthesis the path names
    (`wad.contents.GENMIDI` or anything inside it), with the part of it when
    the path goes into its voices, owned by the caller; null for any other
    path
    */
    static DoomViewerInstrumentSelection* instrumentOf(
        const java::String& elementName);

    /**
    The converse of instrumentOf, for a viewer that asks its host to select
    what the user picked.
    @param lump the lump of the instruments
    @param instrument the index of the instrument
    @return the element path of the part
    */
    static java::String pathOfInstrument(const java::String& lump, int instrument,
                                  const FmInstrumentPart& part);

    /**
    @param elementName an element path
    @param type the type of the element given by the host
    @return the lump of the map whose REJECT matrix the path names, or an
    empty string when it names none
    */
    static java::String sectorReachRejectionOf(const java::String& elementName,
                                               const java::String& type);

    /**
    @param elementName an element path
    @param type the type of the element given by the host
    @return what the path names of the BLOCKMAP of a map, owned by the
    caller, or nullptr when it names nothing of it: the whole grid for the
    lump, its header (or deeper), its offsets or its lists; a block for an
    offset; a list, and maybe one of its words, for a list or deeper
    */
    static DoomViewerBlockGridSelection* blockGridOf(
        const java::String& elementName, const java::String& type);

    /**
    @param elementName an element path
    @param type the type of the element given by the host
    @return the demo the path names, owned by the caller, or nullptr when it
    names no demo
    */
    static DoomViewerDemoSelection* demoOf(const java::String& elementName,
                                           const java::String& type);

    /**
    @param elementName an element path
    @param type the type of the element given by the host
    @return the things of a map the path names, owned by the caller, or
    nullptr when it names no thing
    */
    static DoomViewerThingSelection* thingOf(const java::String& elementName,
                                             const java::String& type);

    /**
    @param elementName an element path
    @param type the type of the element given by the host
    @return the vertices of a map the path names, owned by the caller, or
    nullptr when it names no vertex
    */
    static DoomViewerVertexSelection* vertexOf(
        const java::String& elementName, const java::String& type);

    /**
    The converse of vertexOf, for a viewer that asks its host to select the
    vertex the user picked.
    @param lump the name of the lump of the map
    @param vertex the index of the vertex among the vertices of the map
    @return the element path of the vertex, whose type is VERTEX_TYPE
    */
    static java::String pathOfVertex(const java::String& lump, int vertex);

    /**
    @param elementName an element path
    @param type the type of the element given by the host
    @return the lines of a map the path names, owned by the caller, or nullptr
    when it names no line
    */
    static DoomViewerLineSelection* lineOf(const java::String& elementName,
                                           const java::String& type);

    /**
    The converse of lineOf, for a viewer that asks its host to select the line
    the user picked.
    @param lump the name of the lump of the map
    @param line the index of the line among the lines of the map
    @return the element path of the line, whose type is LINE_TYPE
    */
    static java::String pathOfLine(const java::String& lump, int line);

    /**
    @param elementName an element path
    @param type the type of the element given by the host
    @return the sides of the lines of a map the path names, owned by the
    caller, or nullptr when it names no side
    */
    static DoomViewerLineSideSelection* lineSideOf(
        const java::String& elementName, const java::String& type);

    /**
    The converse of lineSideOf, for a viewer that asks its host to select the
    side the user picked.
    @param lump the name of the lump of the map
    @param lineSide the index of the side among the sides of the lines of the
    map
    @return the element path of the side, whose type is LINE_SIDE_TYPE
    */
    static java::String pathOfLineSide(const java::String& lump, int lineSide);

    /**
    @param elementName an element path
    @param type the type of the element given by the host
    @return the sectors of a map the path names, owned by the caller, or
    nullptr when it names no sector
    */
    static DoomViewerSectorSelection* sectorOf(
        const java::String& elementName, const java::String& type);

    /**
    The converse of sectorOf, for a viewer that asks its host to select the
    sector the user picked.
    @param lump the name of the lump of the map
    @param sector the index of the sector among the sectors of the map
    @return the element path of the sector, whose type is SECTOR_TYPE
    */
    static java::String pathOfSector(const java::String& lump, int sector);

    /**
    @param elementName an element path
    @param type the type of the element given by the host
    @return the nodes of the BSP of a map the path names, owned by the
    caller, or nullptr when it names no node
    */
    static DoomViewerNodeSelection* nodeOf(
        const java::String& elementName, const java::String& type);

    /**
    The converse of nodeOf, for a viewer that asks its host to select the node
    the user picked.
    @param lump the name of the lump of the map
    @param node the index of the node among the nodes of the BSP of the map
    @return the element path of the node, whose type is NODE_TYPE
    */
    static java::String pathOfNode(const java::String& lump, int node);

    /**
    @param elementName an element path
    @param type the type of the element given by the host
    @return the line segments of the BSP of a map the path names, owned by
    the caller, or nullptr when it names no line segment
    */
    static DoomViewerLineSegmentSelection* lineSegmentOf(
        const java::String& elementName, const java::String& type);

    /**
    The converse of lineSegmentOf, for a viewer that asks its host to select
    the line segment the user picked.
    @param lump the name of the lump of the map
    @param lineSegment the index of the line segment among the line segments
    of the BSP of the map
    @return the element path of the line segment, whose type is
    LINE_SEGMENT_TYPE
    */
    static java::String pathOfLineSegment(const java::String& lump,
                                          int lineSegment);

    /**
    @param elementName an element path
    @param type the type of the element given by the host
    @return the leaves of the BSP of a map the path names, owned by the
    caller, or nullptr when it names no leaf
    */
    static DoomViewerLeafSelection* leafOf(
        const java::String& elementName, const java::String& type);

    /**
    The converse of leafOf, for a viewer that asks its host to select the leaf
    the user picked.
    @param lump the name of the lump of the map
    @param leaf the index of the leaf among the leaves of the BSP of the map
    @return the element path of the leaf, whose type is LEAF_TYPE
    */
    static java::String pathOfLeaf(const java::String& lump, int leaf);

    /**
    @param elementName an element path
    @return the lump of a path inside a lump (`wad.contents.<lump>`,
    `wad.contents.<folder>.<lump>` or deeper), or an empty string for any
    other path
    */
    static java::String lumpOf(const java::String& elementName);

private:
    /**
    The path of the lump of a map, in the folder `Levels`
    */
    static java::String mapPathOf(const java::String& lump);

    static bool isFolder(const java::String& segment);

    /**
    The segments of a path without its folder when it is inside a lump of a
    folder (`wad.contents.<folder>.<lump>` or deeper), so that the lump is the
    third one; the path split as it is otherwise
    */
    static java::ArrayList<java::String> segmentsOf(const java::String& elementName);

    /**
    The segments of a path inside a map (`wad.contents.Levels.<map>` or
    deeper) without the folder, so that the lump is the third one; none for
    any other path
    */
    static java::ArrayList<java::String> mapSegmentsOf(const java::String& elementName);

    /**
    The segments of a path inside a lump of a folder
    (`wad.contents.<folder>.<lump>` or deeper) without the folder, so that the
    lump is the third one; none for any other path
    */
    static java::ArrayList<java::String> folderSegmentsOf(
        const java::String& elementName, const char* folder);

    /**
    The name of a lump, also when the host names it with its index in its
    folder (`DSPISTOL[1]`)
    */
    static java::String withoutIndex(const java::String& segment);

    static java::ArrayList<java::String> withoutSegment(
        const java::ArrayList<java::String>& segments, int index);

    /**
    @return the segments of a path, separated by dots, the empty ones
    included (Java's `split("\\.", -1)`)
    */
    static java::ArrayList<java::String> split(const java::String& elementName);

    /**
    @return whether the segments name a lump: `wad.contents.<lump>` or deeper
    */
    static bool isInALump(const java::ArrayList<java::String>& segments);

    /**
    The segments of the path of an array of a map that DoomWadPersistence
    puts in a group of the map (`wad.contents.Levels.<map>.<group>.<array>`
    or deeper), without the folder and the group, so that the lump is the
    third one and the array the fourth; an empty list for any other path
    */
    static java::ArrayList<java::String> segmentsOfGroupedArray(
        const java::String& elementName, const char* group, const char* array);

    /**
    @return the index of a segment `<name>[<index>]` with 1 to
    MAXIMUM_DIGITS digits, or -1 when the segment is not one
    */
    static int indexOf(const java::String& segment, const char* name);

    /**
    The part that the segments after the one of the instrument name
    */
    static FmInstrumentPart instrumentPartOf(
        const java::ArrayList<java::String>& segments);
};

#endif
