#include "vsdk/toolkit/gui/viewer/doom/DoomViewerElementPath.h"

#include "java/util/ArrayList.txx"

constexpr const char* DoomViewerElementPath::ROOT;
constexpr const char* DoomViewerElementPath::VERTEX_TYPE;
constexpr const char* DoomViewerElementPath::LINE_TYPE;
constexpr const char* DoomViewerElementPath::LINE_SIDE_TYPE;
constexpr const char* DoomViewerElementPath::SECTOR_TYPE;
constexpr const char* DoomViewerElementPath::NODE_TYPE;
constexpr const char* DoomViewerElementPath::LEAF_TYPE;
constexpr const char* DoomViewerElementPath::LINE_SEGMENT_TYPE;
constexpr const char* DoomViewerElementPath::MUSIC_EVENT_TYPE;
constexpr const char* DoomViewerElementPath::INSTRUMENT_TYPE;
constexpr const char* DoomViewerElementPath::CONTENTS;
constexpr const char* DoomViewerElementPath::LEVELS;
constexpr const char* DoomViewerElementPath::FLAT_TEXTURES;
constexpr const char* DoomViewerElementPath::WALL_TEXTURES;
constexpr const char* DoomViewerElementPath::SPRITES;
constexpr const char* DoomViewerElementPath::HUD;
constexpr const char* DoomViewerElementPath::GUI;
constexpr const char* DoomViewerElementPath::FONT;
constexpr const char* DoomViewerElementPath::PATCHES;
constexpr const char* DoomViewerElementPath::TEXTURES;
constexpr const char* DoomViewerElementPath::TEXTURE_OFFSETS;
constexpr const char* DoomViewerElementPath::TEXTURE_PATCHES;
constexpr const char* DoomViewerElementPath::DEMOS;
constexpr const char* DoomViewerElementPath::SOUNDS;
constexpr const char* DoomViewerElementPath::MIDI;
constexpr const char* DoomViewerElementPath::MUSIC_TRACK;
constexpr const char* DoomViewerElementPath::INSTRUMENT_BANK;
constexpr const char* DoomViewerElementPath::INSTRUMENTS;
constexpr const char* DoomViewerElementPath::INSTRUMENT_NAMES;
constexpr const char* DoomViewerElementPath::VOICES;
constexpr const char* DoomViewerElementPath::MODULATOR;
constexpr const char* DoomViewerElementPath::CARRIER;
constexpr const char* DoomViewerElementPath::FEEDBACK;
constexpr const char* DoomViewerElementPath::NOTE_OFFSET;
constexpr const char* DoomViewerElementPath::GEOMETRY;
constexpr const char* DoomViewerElementPath::BSP_2D;
constexpr const char* DoomViewerElementPath::PALETTES_TYPE;
constexpr const char* DoomViewerElementPath::COLOR_MAPS_TYPE;
constexpr const char* DoomViewerElementPath::TEXT_SCREEN_TYPE;
constexpr const char* DoomViewerElementPath::DEMO_TYPE;
constexpr const char* DoomViewerElementPath::COMMANDS;
constexpr const char* DoomViewerElementPath::COMMANDS_TYPE;
constexpr const char* DoomViewerElementPath::THINGS;
constexpr const char* DoomViewerElementPath::THINGS_TYPE;
constexpr const char* DoomViewerElementPath::VERTICES;
constexpr const char* DoomViewerElementPath::VERTICES_TYPE;
constexpr const char* DoomViewerElementPath::LINES;
constexpr const char* DoomViewerElementPath::LINES_TYPE;
constexpr const char* DoomViewerElementPath::LINE_SIDES;
constexpr const char* DoomViewerElementPath::LINE_SIDES_TYPE;
constexpr const char* DoomViewerElementPath::SECTORS;
constexpr const char* DoomViewerElementPath::SECTORS_TYPE;
constexpr const char* DoomViewerElementPath::NODES;
constexpr const char* DoomViewerElementPath::NODES_TYPE;
constexpr const char* DoomViewerElementPath::LINE_SEGMENTS;
constexpr const char* DoomViewerElementPath::LINE_SEGMENTS_TYPE;
constexpr const char* DoomViewerElementPath::LEAVES;
constexpr const char* DoomViewerElementPath::LEAVES_TYPE;
constexpr const char* DoomViewerElementPath::REJECT;
constexpr const char* DoomViewerElementPath::REJECT_TYPE;
constexpr const char* DoomViewerElementPath::BLOCK_MAP;
constexpr const char* DoomViewerElementPath::BLOCK_MAP_TYPE;
constexpr const char* DoomViewerElementPath::BLOCK_MAP_HEADER;
constexpr const char* DoomViewerElementPath::BLOCK_MAP_OFFSETS;
constexpr const char* DoomViewerElementPath::BLOCK_MAP_LISTS;
constexpr int DoomViewerElementPath::MAXIMUM_DIGITS;

DoomViewerPaletteSelection* DoomViewerElementPath::paletteOf(
    const java::String& elementName, const java::String& type)
{
    const java::ArrayList<java::String> segments = split(elementName);
    if ( !isInALump(segments) ) {
        return nullptr;
    }
    const java::String& lump = segments.get(2);
    if ( segments.size() == 3 ) {
        return type.equals(PALETTES_TYPE) ?
            new DoomViewerPaletteSelection(lump, 0, -1) : nullptr;
    }
    const int palette = indexOf(segments.get(3), "palette");
    if ( palette < 0 ) {
        return nullptr;
    }
    if ( segments.size() == 4 ) {
        return new DoomViewerPaletteSelection(lump, palette, -1);
    }
    const int color = indexOf(segments.get(4), "color");
    if ( color < 0 ) {
        return nullptr;
    }
    return new DoomViewerPaletteSelection(lump, palette, color);
}

DoomViewerColorMapSelection* DoomViewerElementPath::colorMapOf(
    const java::String& elementName, const java::String& type)
{
    const java::ArrayList<java::String> segments = split(elementName);
    if ( !isInALump(segments) ) {
        return nullptr;
    }
    const java::String& lump = segments.get(2);
    if ( segments.size() == 3 ) {
        return type.equals(COLOR_MAPS_TYPE) ?
            new DoomViewerColorMapSelection(lump, 0) : nullptr;
    }
    const int map = indexOf(segments.get(3), "colorMap");
    return map >= 0 ? new DoomViewerColorMapSelection(lump, map) : nullptr;
}

java::String DoomViewerElementPath::textScreenOf(
    const java::String& elementName, const java::String& type)
{
    const java::ArrayList<java::String> segments = split(elementName);
    if ( segments.size() != 4 || !isInALump(segments) ||
         !segments.get(2).equals(GUI) || !type.equals(TEXT_SCREEN_TYPE) ) {
        return java::String();
    }
    return segments.get(3);
}

java::String DoomViewerElementPath::textureLumpOf(
    const java::String& elementName)
{
    const java::ArrayList<java::String> segments = split(elementName);
    if ( segments.size() < 4 || !isInALump(segments) ||
         (!segments.get(2).equals(FLAT_TEXTURES) &&
          !segments.get(2).equals(WALL_TEXTURES) &&
          !segments.get(2).equals(SPRITES) &&
          !segments.get(2).equals(HUD) && !segments.get(2).equals(GUI) &&
          !segments.get(2).equals(FONT)) ) {
        return java::String();
    }
    return segments.get(3);
}

DoomViewerTextureSelection* DoomViewerElementPath::textureOf(
    const java::String& elementName)
{
    const java::ArrayList<java::String> segments =
        folderSegmentsOf(elementName, PATCHES);
    if ( segments.size() < 3 || (!segments.get(2).equals("TEXTURE1") &&
                                 !segments.get(2).equals("TEXTURE2")) ) {
        return nullptr;
    }
    if ( segments.size() < 5 ) {
        return new DoomViewerTextureSelection(segments.get(2), 0, -1);
    }
    const int offset = indexOf(segments.get(4), "offset");
    if ( segments.get(3).equals(TEXTURE_OFFSETS) && offset >= 0 ) {
        return new DoomViewerTextureSelection(segments.get(2), offset, -1);
    }
    const int texture = indexOf(segments.get(4), "texture");
    if ( !segments.get(3).equals(TEXTURES) || texture < 0 ) {
        return nullptr;
    }
    const int patch = segments.size() > 6 &&
        segments.get(5).equals(TEXTURE_PATCHES) ?
        indexOf(segments.get(6), "patch") : -1;
    return new DoomViewerTextureSelection(segments.get(2), texture, patch);
}

java::String DoomViewerElementPath::soundOf(const java::String& elementName)
{
    const java::ArrayList<java::String> segments =
        folderSegmentsOf(elementName, SOUNDS);
    return segments.isEmpty() ? java::String() : withoutIndex(segments.get(2));
}

DoomViewerMusicSelection* DoomViewerElementPath::musicOf(
    const java::String& elementName)
{
    const java::ArrayList<java::String> segments =
        folderSegmentsOf(elementName, MIDI);
    if ( segments.isEmpty() ) {
        return nullptr;
    }
    const java::String path = java::String(ROOT) + "." + CONTENTS + "." +
        MIDI + "." + segments.get(2);
    const int event = segments.size() > 4 && segments.get(3).equals(MUSIC_TRACK) ?
        indexOf(segments.get(4), "event") : -1;
    return new DoomViewerMusicSelection(path, withoutIndex(segments.get(2)),
                                        event);
}

java::String DoomViewerElementPath::pathOfMusicEvent(
    const java::String& musicPath, int event)
{
    return musicPath + "." + MUSIC_TRACK + ".event[" +
        java::String::valueOf(event) + "]";
}

DoomViewerInstrumentSelection* DoomViewerElementPath::instrumentOf(
    const java::String& elementName)
{
    const java::ArrayList<java::String> segments = split(elementName);
    if ( !isInALump(segments) || !segments.get(2).equals(INSTRUMENT_BANK) ) {
        return nullptr;
    }
    const java::String& lump = segments.get(2);
    if ( segments.size() < 5 ) {
        return new DoomViewerInstrumentSelection(
            lump, -1, FmInstrumentPart::ofInstrument());
    }
    const int name = indexOf(segments.get(4), "instrumentName");
    if ( segments.get(3).equals(INSTRUMENT_NAMES) && name >= 0 ) {
        return new DoomViewerInstrumentSelection(
            lump, name, FmInstrumentPart::ofInstrument());
    }
    const int instrument = indexOf(segments.get(4), "instrument");
    if ( !segments.get(3).equals(INSTRUMENTS) || instrument < 0 ) {
        return new DoomViewerInstrumentSelection(
            lump, -1, FmInstrumentPart::ofInstrument());
    }
    return new DoomViewerInstrumentSelection(lump, instrument,
                                             instrumentPartOf(segments));
}

FmInstrumentPart DoomViewerElementPath::instrumentPartOf(
    const java::ArrayList<java::String>& segments)
{
    if ( segments.size() < 7 || !segments.get(5).equals(VOICES) ) {
        return FmInstrumentPart::ofInstrument();
    }
    const int index = indexOf(segments.get(6), "voice");
    if ( index < 0 || index > 1 ) {
        return FmInstrumentPart::ofInstrument();
    }
    const java::String section =
        segments.size() > 7 ? segments.get(7) : java::String();
    const int field = segments.size() > 8 ?
        FmInstrumentPart::findField(segments.get(8)) : FmInstrumentPart::NONE;
    if ( section.equals(MODULATOR) ) {
        return FmInstrumentPart(FmInstrumentSection::MODULATOR, index, field);
    }
    if ( section.equals(CARRIER) ) {
        return FmInstrumentPart(FmInstrumentSection::CARRIER, index, field);
    }
    if ( section.equals(FEEDBACK) ) {
        return FmInstrumentPart(FmInstrumentSection::FEEDBACK, index,
                                FmInstrumentPart::NONE);
    }
    if ( section.equals(NOTE_OFFSET) ) {
        return FmInstrumentPart(FmInstrumentSection::KEY_OFFSET, index,
                                FmInstrumentPart::NONE);
    }
    return FmInstrumentPart(FmInstrumentSection::VOICE, index,
                            FmInstrumentPart::NONE);
}

java::String DoomViewerElementPath::pathOfInstrument(
    const java::String& lump, int instrument, const FmInstrumentPart& part)
{
    const java::String path = java::String(ROOT) + "." + CONTENTS + "." +
        lump + "." + INSTRUMENTS + ".instrument[" +
        java::String::valueOf(instrument) + "]";
    const java::String voice = path + "." + VOICES + ".voice[" +
        java::String::valueOf(part.getVoice()) + "]";
    const java::String field = part.getField() == FmInstrumentPart::NONE ?
        java::String() : "." + FmInstrumentPart::getFieldName(part.getField());
    switch ( part.getSection() ) {
      case FmInstrumentSection::VOICE:
        return voice;
      case FmInstrumentSection::MODULATOR:
        return voice + "." + MODULATOR + field;
      case FmInstrumentSection::CARRIER:
        return voice + "." + CARRIER + field;
      case FmInstrumentSection::FEEDBACK:
        return voice + "." + FEEDBACK;
      case FmInstrumentSection::KEY_OFFSET:
        return voice + "." + NOTE_OFFSET;
      default:
        return path;
    }
}

java::String DoomViewerElementPath::sectorReachRejectionOf(
    const java::String& elementName, const java::String& type)
{
    const java::ArrayList<java::String> segments = mapSegmentsOf(elementName);
    if ( segments.size() != 4 || !isInALump(segments) ||
         !segments.get(3).equals(REJECT) || !type.equals(REJECT_TYPE) ) {
        return java::String();
    }
    return segments.get(2);
}

DoomViewerBlockGridSelection* DoomViewerElementPath::blockGridOf(
    const java::String& elementName, const java::String& type)
{
    const java::ArrayList<java::String> segments = mapSegmentsOf(elementName);
    if ( segments.size() < 4 || !isInALump(segments) ||
         !segments.get(3).equals(BLOCK_MAP) ) {
        return nullptr;
    }
    const java::String& lump = segments.get(2);
    if ( segments.size() == 4 ) {
        return type.equals(BLOCK_MAP_TYPE) ?
            new DoomViewerBlockGridSelection(lump, -1, -1, -1) : nullptr;
    }
    if ( segments.get(4).equals(BLOCK_MAP_HEADER) ||
         (segments.size() == 5 && (segments.get(4).equals(BLOCK_MAP_OFFSETS) ||
                                   segments.get(4).equals(BLOCK_MAP_LISTS))) ) {
        return new DoomViewerBlockGridSelection(lump, -1, -1, -1);
    }
    if ( segments.get(4).equals(BLOCK_MAP_OFFSETS) ) {
        const int offset = indexOf(segments.get(5), "offset");
        return offset >= 0 ?
            new DoomViewerBlockGridSelection(lump, offset, -1, -1) : nullptr;
    }
    if ( !segments.get(4).equals(BLOCK_MAP_LISTS) ) {
        return nullptr;
    }
    const int list = indexOf(segments.get(5), "list");
    if ( list < 0 ) {
        return nullptr;
    }
    int word = -1;
    if ( segments.size() > 6 ) {
        word = indexOf(segments.get(6), "line");
        if ( word < 0 ) {
            return nullptr;
        }
    }
    return new DoomViewerBlockGridSelection(lump, -1, list, word);
}

DoomViewerDemoSelection* DoomViewerElementPath::demoOf(
    const java::String& elementName, const java::String& type)
{
    const java::ArrayList<java::String> segments =
        folderSegmentsOf(elementName, DEMOS);
    if ( segments.isEmpty() ) {
        return nullptr;
    }
    const java::String& lump = segments.get(2);
    if ( segments.size() == 3 ) {
        return type.equals(DEMO_TYPE) ?
            new DoomViewerDemoSelection(lump, -1) : nullptr;
    }
    if ( segments.size() == 4 ) {
        return segments.get(3).equals(COMMANDS) && type.equals(COMMANDS_TYPE) ?
            new DoomViewerDemoSelection(lump, -1) : nullptr;
    }
    if ( segments.size() < 5 || !segments.get(3).equals(COMMANDS) ) {
        return nullptr;
    }
    const int command = indexOf(segments.get(4), "command");
    return command >= 0 ? new DoomViewerDemoSelection(lump, command) : nullptr;
}

DoomViewerThingSelection* DoomViewerElementPath::thingOf(
    const java::String& elementName, const java::String& type)
{
    const java::ArrayList<java::String> segments = mapSegmentsOf(elementName);
    if ( segments.size() < 4 || !isInALump(segments) ||
         !segments.get(3).equals(THINGS) ) {
        return nullptr;
    }
    const java::String& lump = segments.get(2);
    if ( segments.size() == 4 ) {
        return type.equals(THINGS_TYPE) ?
            new DoomViewerThingSelection(lump, -1) : nullptr;
    }
    const int thing = indexOf(segments.get(4), "thing");
    return thing >= 0 ? new DoomViewerThingSelection(lump, thing) : nullptr;
}

DoomViewerVertexSelection* DoomViewerElementPath::vertexOf(
    const java::String& elementName, const java::String& type)
{
    const java::ArrayList<java::String> segments =
        segmentsOfGroupedArray(elementName, GEOMETRY, VERTICES);
    if ( segments.isEmpty() ) {
        return nullptr;
    }
    const java::String& lump = segments.get(2);
    if ( segments.size() == 4 ) {
        return type.equals(VERTICES_TYPE) ?
            new DoomViewerVertexSelection(lump, -1) : nullptr;
    }
    const int vertex = indexOf(segments.get(4), "vertex");
    return vertex >= 0 ? new DoomViewerVertexSelection(lump, vertex) : nullptr;
}

java::String DoomViewerElementPath::pathOfVertex(const java::String& lump,
                                                 int vertex)
{
    return mapPathOf(lump) + "." + GEOMETRY + "." +
        VERTICES +
        ".vertex[" + java::String::valueOf(vertex) + "]";
}

DoomViewerLineSelection* DoomViewerElementPath::lineOf(
    const java::String& elementName, const java::String& type)
{
    const java::ArrayList<java::String> segments =
        segmentsOfGroupedArray(elementName, GEOMETRY, LINES);
    if ( segments.isEmpty() ) {
        return nullptr;
    }
    const java::String& lump = segments.get(2);
    if ( segments.size() == 4 ) {
        return type.equals(LINES_TYPE) ?
            new DoomViewerLineSelection(lump, -1) : nullptr;
    }
    const int line = indexOf(segments.get(4), "lineDef");
    return line >= 0 ? new DoomViewerLineSelection(lump, line) : nullptr;
}

java::String DoomViewerElementPath::pathOfLine(const java::String& lump,
                                               int line)
{
    return mapPathOf(lump) + "." + GEOMETRY + "." +
        LINES +
        ".lineDef[" + java::String::valueOf(line) + "]";
}

DoomViewerLineSideSelection* DoomViewerElementPath::lineSideOf(
    const java::String& elementName, const java::String& type)
{
    const java::ArrayList<java::String> segments =
        segmentsOfGroupedArray(elementName, GEOMETRY, LINE_SIDES);
    if ( segments.isEmpty() ) {
        return nullptr;
    }
    const java::String& lump = segments.get(2);
    if ( segments.size() == 4 ) {
        return type.equals(LINE_SIDES_TYPE) ?
            new DoomViewerLineSideSelection(lump, -1) : nullptr;
    }
    const int side = indexOf(segments.get(4), "sideDef");
    return side >= 0 ? new DoomViewerLineSideSelection(lump, side) : nullptr;
}

java::String DoomViewerElementPath::pathOfLineSide(const java::String& lump,
                                                   int lineSide)
{
    return mapPathOf(lump) + "." + GEOMETRY + "." +
        LINE_SIDES +
        ".sideDef[" + java::String::valueOf(lineSide) + "]";
}

DoomViewerSectorSelection* DoomViewerElementPath::sectorOf(
    const java::String& elementName, const java::String& type)
{
    const java::ArrayList<java::String> segments =
        segmentsOfGroupedArray(elementName, GEOMETRY, SECTORS);
    if ( segments.isEmpty() ) {
        return nullptr;
    }
    const java::String& lump = segments.get(2);
    if ( segments.size() == 4 ) {
        return type.equals(SECTORS_TYPE) ?
            new DoomViewerSectorSelection(lump, -1) : nullptr;
    }
    const int sector = indexOf(segments.get(4), "sector");
    return sector >= 0 ? new DoomViewerSectorSelection(lump, sector) : nullptr;
}

java::String DoomViewerElementPath::pathOfSector(const java::String& lump,
                                                 int sector)
{
    return mapPathOf(lump) + "." + GEOMETRY + "." +
        SECTORS +
        ".sector[" + java::String::valueOf(sector) + "]";
}

DoomViewerNodeSelection* DoomViewerElementPath::nodeOf(
    const java::String& elementName, const java::String& type)
{
    const java::ArrayList<java::String> segments =
        segmentsOfGroupedArray(elementName, BSP_2D, NODES);
    if ( segments.isEmpty() ) {
        return nullptr;
    }
    const java::String& lump = segments.get(2);
    if ( segments.size() == 4 ) {
        return type.equals(NODES_TYPE) ?
            new DoomViewerNodeSelection(lump, -1) : nullptr;
    }
    const int node = indexOf(segments.get(4), "node");
    return node >= 0 ? new DoomViewerNodeSelection(lump, node) : nullptr;
}

java::String DoomViewerElementPath::pathOfNode(const java::String& lump,
                                               int node)
{
    return mapPathOf(lump) + "." + BSP_2D + "." +
        NODES +
        ".node[" + java::String::valueOf(node) + "]";
}

DoomViewerLineSegmentSelection* DoomViewerElementPath::lineSegmentOf(
    const java::String& elementName, const java::String& type)
{
    const java::ArrayList<java::String> segments =
        segmentsOfGroupedArray(elementName, BSP_2D, LINE_SEGMENTS);
    if ( segments.isEmpty() ) {
        return nullptr;
    }
    const java::String& lump = segments.get(2);
    if ( segments.size() == 4 ) {
        return type.equals(LINE_SEGMENTS_TYPE) ?
            new DoomViewerLineSegmentSelection(lump, -1) : nullptr;
    }
    const int lineSegment = indexOf(segments.get(4), "seg");
    return lineSegment >= 0 ?
        new DoomViewerLineSegmentSelection(lump, lineSegment) : nullptr;
}

java::String DoomViewerElementPath::pathOfLineSegment(const java::String& lump,
                                                      int lineSegment)
{
    return mapPathOf(lump) + "." + BSP_2D + "." +
        LINE_SEGMENTS + ".seg[" + java::String::valueOf(lineSegment) + "]";
}

DoomViewerLeafSelection* DoomViewerElementPath::leafOf(
    const java::String& elementName, const java::String& type)
{
    const java::ArrayList<java::String> segments =
        segmentsOfGroupedArray(elementName, BSP_2D, LEAVES);
    if ( segments.isEmpty() ) {
        return nullptr;
    }
    const java::String& lump = segments.get(2);
    if ( segments.size() == 4 ) {
        return type.equals(LEAVES_TYPE) ?
            new DoomViewerLeafSelection(lump, -1) : nullptr;
    }
    const int leaf = indexOf(segments.get(4), "subSector");
    return leaf >= 0 ? new DoomViewerLeafSelection(lump, leaf) : nullptr;
}

java::String DoomViewerElementPath::pathOfLeaf(const java::String& lump,
                                               int leaf)
{
    return mapPathOf(lump) + "." + BSP_2D + "." +
        LEAVES + ".subSector[" + java::String::valueOf(leaf) + "]";
}

java::String DoomViewerElementPath::lumpOf(const java::String& elementName)
{
    const java::ArrayList<java::String> segments = segmentsOf(elementName);
    if ( !isInALump(segments) || isFolder(segments.get(2)) ) {
        return java::String();
    }
    return segments.get(2);
}

java::String DoomViewerElementPath::mapPathOf(const java::String& lump)
{
    return java::String(ROOT) + "." + CONTENTS + "." + LEVELS + "." + lump;
}

bool DoomViewerElementPath::isFolder(const java::String& segment)
{
    return segment.equals(LEVELS) || segment.equals(FLAT_TEXTURES) ||
        segment.equals(WALL_TEXTURES) || segment.equals(SPRITES) ||
        segment.equals(HUD) || segment.equals(GUI) ||
        segment.equals(FONT) || segment.equals(PATCHES) ||
        segment.equals(DEMOS) || segment.equals(SOUNDS) ||
        segment.equals(MIDI);
}

java::ArrayList<java::String> DoomViewerElementPath::segmentsOf(
    const java::String& elementName)
{
    const java::ArrayList<java::String> segments = split(elementName);
    if ( segments.size() < 4 || !isInALump(segments) ||
         !isFolder(segments.get(2)) ) {
        return segments;
    }
    return withoutSegment(segments, 2);
}

java::ArrayList<java::String> DoomViewerElementPath::mapSegmentsOf(
    const java::String& elementName)
{
    return folderSegmentsOf(elementName, LEVELS);
}

java::ArrayList<java::String> DoomViewerElementPath::folderSegmentsOf(
    const java::String& elementName, const char* folder)
{
    const java::ArrayList<java::String> segments = split(elementName);
    if ( segments.size() < 4 || !isInALump(segments) ||
         !segments.get(2).equals(folder) ) {
        return java::ArrayList<java::String>();
    }
    return withoutSegment(segments, 2);
}

java::String DoomViewerElementPath::withoutIndex(const java::String& segment)
{
    const int bracket = segment.indexOf("[");
    if ( bracket <= 0 ) {
        return segment;
    }
    const java::String name = segment.substring(0, bracket);
    return indexOf(segment, name.c_str()) >= 0 ? name : segment;
}

java::ArrayList<java::String> DoomViewerElementPath::withoutSegment(
    const java::ArrayList<java::String>& segments, int index)
{
    java::ArrayList<java::String> without;
    for ( int i = 0; i < segments.size(); i++ ) {
        if ( i != index ) {
            without.add(segments.get(i));
        }
    }
    return without;
}

java::ArrayList<java::String> DoomViewerElementPath::split(
    const java::String& elementName)
{
    java::ArrayList<java::String> segments;
    int start = 0;
    while ( true ) {
        int dot = elementName.indexOf('.', start);
        segments.add(dot < 0 ? elementName.substring(start) :
            elementName.substring(start, dot));
        if ( dot < 0 ) {
            break;
        }
        start = dot + 1;
    }
    return segments;
}

java::ArrayList<java::String> DoomViewerElementPath::segmentsOfGroupedArray(
    const java::String& elementName, const char* group, const char* array)
{
    const java::ArrayList<java::String> segments = mapSegmentsOf(elementName);
    if ( segments.size() < 5 || !segments.get(3).equals(group) ||
         !segments.get(4).equals(array) ) {
        return java::ArrayList<java::String>();
    }
    return withoutSegment(segments, 3);
}

bool DoomViewerElementPath::isInALump(
    const java::ArrayList<java::String>& segments)
{
    return segments.size() >= 3 && segments.get(0).equals(ROOT) &&
        segments.get(1).equals(CONTENTS);
}

int DoomViewerElementPath::indexOf(const java::String& segment,
                                   const char* name)
{
    const java::String prefix = java::String(name) + "[";
    const int digits = segment.length() - prefix.length() - 1;
    if ( !segment.startsWith(prefix.c_str()) ||
         segment.charAt(segment.length() - 1) != ']' ||
         digits < 1 || digits > MAXIMUM_DIGITS ) {
        return -1;
    }
    int index = 0;
    for ( int i = 0; i < digits; i++ ) {
        const char c = segment.charAt(prefix.length() + i);
        if ( c < '0' || c > '9' ) {
            return -1;
        }
        index = index * 10 + (c - '0');
    }
    return index;
}
