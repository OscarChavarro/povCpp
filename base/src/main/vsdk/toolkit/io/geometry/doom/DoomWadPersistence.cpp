#include "java/io/IOException.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomSector.h"
#include "vsdk/toolkit/io/PersistenceElement.h"
#include "vsdk/toolkit/io/geometry/doom/DoomDemoPersistence.h"
#include "vsdk/toolkit/io/geometry/doom/DoomMapPersistence.h"
#include "vsdk/toolkit/io/geometry/doom/DoomWadPersistence.h"
#include "vsdk/toolkit/io/geometry/doom/wad/DoomLumpKinds.h"
#include "vsdk/toolkit/io/geometry/doom/wad/WadArchivePersistence.h"
#include "vsdk/toolkit/io/geometry/doom/wad/WadHeader.h"
#include "vsdk/toolkit/io/geometry/doom/wad/WadLump.h"
#include "vsdk/toolkit/io/image/doom/DoomColorMapPersistence.h"
#include "vsdk/toolkit/io/image/doom/DoomPalettePersistence.h"
#include "vsdk/toolkit/io/image/doom/DoomPicturePersistence.h"
#include "vsdk/toolkit/io/image/doom/DoomTextScreenPersistence.h"
#include "vsdk/toolkit/io/image/doom/DoomTextureDefinitionPersistence.h"
#include "vsdk/toolkit/io/music/doom/DmxGusPatchMapPersistence.h"
#include "vsdk/toolkit/io/music/doom/DmxInstrumentBankPersistence.h"
#include "vsdk/toolkit/io/music/doom/MusPersistence.h"
#include "vsdk/toolkit/io/sound/DmxPcSpeakerPersistence.h"
#include "vsdk/toolkit/io/sound/DmxSoundPersistence.h"
#include "vsdk/toolkit/media/RGBColorPalette.h"
#include "vsdk/toolkit/media/doom/DoomColorMaps.h"
#include "vsdk/toolkit/media/doom/DoomTextScreen.h"
#include "vsdk/toolkit/media/music/MidiSequence.h"
#include "vsdk/toolkit/media/music/synthesis/FmInstrumentBank.h"
#include "vsdk/toolkit/media/music/synthesis/SampledInstrumentMap.h"
#include "vsdk/toolkit/media/sound/PcSpeakerSound.h"
#include "vsdk/toolkit/media/sound/PcmSound.h"

constexpr const char *DoomWadPersistence::CONTENTS_TYPE;
constexpr const char *DoomWadPersistence::DEMO_TYPE;
constexpr const char *DoomWadPersistence::PALETTES_TYPE;
constexpr const char *DoomWadPersistence::COLOR_MAPS_TYPE;
constexpr const char *DoomWadPersistence::TEXT_SCREEN_TYPE;
constexpr const char *DoomWadPersistence::GEOMETRY_TYPE;
constexpr const char *DoomWadPersistence::BSP_2D_TYPE;
constexpr const char *DoomWadPersistence::GEOMETRY;
constexpr const char *DoomWadPersistence::LEVELS_TYPE;
constexpr const char *DoomWadPersistence::FLAT_TEXTURES_TYPE;
constexpr const char *DoomWadPersistence::WALL_TEXTURES_TYPE;
constexpr const char *DoomWadPersistence::SPRITES_TYPE;
constexpr const char *DoomWadPersistence::HUD_TYPE;
constexpr const char *DoomWadPersistence::GUI_TYPE;
constexpr const char *DoomWadPersistence::FONT_TYPE;
constexpr const char *DoomWadPersistence::DEMOS_TYPE;
constexpr const char *DoomWadPersistence::SOUNDS_TYPE;
constexpr const char *DoomWadPersistence::MIDI_TYPE;
constexpr const char *DoomWadPersistence::PATCHES_TYPE;
constexpr const char *DoomWadPersistence::PATCH_NAMES_TYPE;
constexpr const char *DoomWadPersistence::TEXTURE_DEFINITIONS_TYPE;
constexpr const char *DoomWadPersistence::MUSIC_TYPE;
constexpr const char *DoomWadPersistence::INSTRUMENT_BANK_TYPE;
constexpr const char *DoomWadPersistence::BSP_2D;
constexpr const char *DoomWadPersistence::LEVELS;
constexpr const char *DoomWadPersistence::FLAT_TEXTURES;
constexpr const char *DoomWadPersistence::WALL_TEXTURES;
constexpr const char *DoomWadPersistence::SPRITES;
constexpr const char *DoomWadPersistence::HUD;
constexpr const char *DoomWadPersistence::GUI;
constexpr const char *DoomWadPersistence::FONT;
constexpr const char *DoomWadPersistence::DEMOS;
constexpr const char *DoomWadPersistence::SOUNDS;
constexpr const char *DoomWadPersistence::MIDI;
constexpr const char *DoomWadPersistence::PATCHES;

void DoomWadPersistence::seek(PersistenceElement &wad, int position)
{
    const int status = wad.seek(position);
    if (status != PERSISTENCE_OK)
    {
        throw java::IOException(java::String("DoomWadPersistence: can not seek ") +
                                java::String::valueOf(static_cast<long>(position)) + " (status " +
                                java::String::valueOf(static_cast<long>(status)) + ")");
    }
}

WadDirectory DoomWadPersistence::importWad(PersistenceElement &wad)
{
    const WadHeader header = WadArchivePersistence::importHeader(wad);
    seek(wad, header.getDirectoryPosition());
    const WadDirectory directory = WadArchivePersistence::importEntries(wad, header);
    const java::ArrayList<int> kinds = DoomLumpKinds::classify(directory);

    java::ArrayList<int> order;
    const int patchNamesLump = directory.findLump("PNAMES");
    if (patchNamesLump >= 0)
    {
        order.add(patchNamesLump);
    }
    for (int i = 0; i < directory.getLumpCount(); i++)
    {
        if (i != patchNamesLump)
        {
            order.add(i);
        }
    }

    DoomPatchNames patchNames;
    java::ArrayList<java::String> foldersRead;
    PersistenceLabel *contentsLabel = wad.startLabel(CONTENTS_TYPE, "contents");
    for (int k = 0; k < order.size(); k++)
    {
        const int index = order.get(k);
        const int kind = kinds.get(index);
        const java::String folder = folderOf(kind);
        if (!isRead(directory, kinds, index) || (!folder.isEmpty() && foldersRead.contains(folder)))
        {
            continue;
        }
        // One label per entry of contents, opened here, so that each entry is an iteration of this loop
        const java::String type = folder.isEmpty() ? labelType(kind) : folderType(kind);
        PersistenceLabel *label = wad.startLabel(type.c_str(),
                                                 folder.isEmpty() ? directory.getLump(index).getName().c_str()
                                                                  : folder.c_str());
        if (folder.isEmpty())
        {
            tryImportLump(wad, directory, index, kind, patchNames);
        }
        else
        {
            foldersRead.add(folder);
            importFolder(wad, directory, kinds, order, k, patchNames);
        }
        wad.endLabel(label);
    }
    wad.endLabel(contentsLabel);
    return directory;
}

void DoomWadPersistence::importFolder(PersistenceElement &wad, const WadDirectory &directory,
                                      const java::ArrayList<int> &kinds, const java::ArrayList<int> &order,
                                      int first, DoomPatchNames &patchNames)
{
    const java::String folder = folderOf(kinds.get(order.get(first)));
    for (int k = first; k < order.size(); k++)
    {
        const int i = order.get(k);
        if (isRead(directory, kinds, i) && folder.equals(folderOf(kinds.get(i))))
        {
            const java::String type = labelType(kinds.get(i));
            PersistenceLabel *label = wad.startLabel(type.c_str(), directory.getLump(i).getName().c_str());
            tryImportLump(wad, directory, i, kinds.get(i), patchNames);
            wad.endLabel(label);
        }
    }
}

bool DoomWadPersistence::isRead(const WadDirectory &directory, const java::ArrayList<int> &kinds, int index)
{
    const int kind = kinds.get(index);
    return kind != DoomLumpKinds::MARKER && kind != DoomLumpKinds::MAP_DATA &&
           (kind == DoomLumpKinds::MAP || directory.getLump(index).getSize() > 0);
}

java::String DoomWadPersistence::folderOf(int kind)
{
    switch (kind)
    {
    case DoomLumpKinds::MAP:
        return LEVELS;
    case DoomLumpKinds::FLAT:
        return FLAT_TEXTURES;
    case DoomLumpKinds::WALL_PATCH:
        return WALL_TEXTURES;
    case DoomLumpKinds::SPRITE:
        return SPRITES;
    case DoomLumpKinds::HUD_PICTURE:
        return HUD;
    case DoomLumpKinds::TEXT_SCREEN:
    case DoomLumpKinds::GUI_PICTURE:
        return GUI;
    case DoomLumpKinds::FONT_PICTURE:
        return FONT;
    case DoomLumpKinds::DEMO:
        return DEMOS;
    case DoomLumpKinds::SOUND:
    case DoomLumpKinds::PC_SPEAKER_SOUND:
        return SOUNDS;
    case DoomLumpKinds::MUSIC:
        return MIDI;
    case DoomLumpKinds::TEXTURE_DEFINITIONS:
    case DoomLumpKinds::PATCH_NAMES:
        return PATCHES;
    default:
        return java::String();
    }
}

java::String DoomWadPersistence::folderType(int kind)
{
    switch (kind)
    {
    case DoomLumpKinds::MAP:
        return LEVELS_TYPE;
    case DoomLumpKinds::FLAT:
        return FLAT_TEXTURES_TYPE;
    case DoomLumpKinds::SPRITE:
        return SPRITES_TYPE;
    case DoomLumpKinds::HUD_PICTURE:
        return HUD_TYPE;
    case DoomLumpKinds::TEXT_SCREEN:
    case DoomLumpKinds::GUI_PICTURE:
        return GUI_TYPE;
    case DoomLumpKinds::FONT_PICTURE:
        return FONT_TYPE;
    case DoomLumpKinds::DEMO:
        return DEMOS_TYPE;
    case DoomLumpKinds::SOUND:
    case DoomLumpKinds::PC_SPEAKER_SOUND:
        return SOUNDS_TYPE;
    case DoomLumpKinds::MUSIC:
        return MIDI_TYPE;
    case DoomLumpKinds::TEXTURE_DEFINITIONS:
    case DoomLumpKinds::PATCH_NAMES:
        return PATCHES_TYPE;
    default:
        return WALL_TEXTURES_TYPE;
    }
}

void DoomWadPersistence::tryImportLump(PersistenceElement &wad, const WadDirectory &directory, int index, int kind,
                                       DoomPatchNames &patchNames)
{
    try
    {
        importLump(wad, directory, index, kind, patchNames);
    }
    catch (const java::IOException &)
    {
        // The lump stays as what was read of it
    }
}

java::String DoomWadPersistence::labelType(int kind)
{
    switch (kind)
    {
    case DoomLumpKinds::PALETTE:
        return PALETTES_TYPE;
    case DoomLumpKinds::COLOR_MAPS:
        return COLOR_MAPS_TYPE;
    case DoomLumpKinds::TEXT_SCREEN:
        return TEXT_SCREEN_TYPE;
    case DoomLumpKinds::DEMO:
        return DEMO_TYPE;
    case DoomLumpKinds::MUSIC:
        return MUSIC_TYPE;
    case DoomLumpKinds::INSTRUMENT_BANK:
        return INSTRUMENT_BANK_TYPE;
    case DoomLumpKinds::PATCH_NAMES:
        return PATCH_NAMES_TYPE;
    case DoomLumpKinds::TEXTURE_DEFINITIONS:
        return TEXTURE_DEFINITIONS_TYPE;
    default:
        return DoomLumpKinds::getName(kind);
    }
}

void DoomWadPersistence::importLump(PersistenceElement &wad, const WadDirectory &directory, int index, int kind,
                                    DoomPatchNames &patchNames)
{
    const WadLump &lump = directory.getLump(index);
    const int size = lump.getSize();
    if (kind == DoomLumpKinds::MAP)
    {
        importMapLumps(wad, directory, index);
        return;
    }
    seek(wad, lump.getPosition());
    switch (kind)
    {
    case DoomLumpKinds::PALETTE:
    {
        const java::ArrayList<RGBColorPalette *> palettes = DoomPalettePersistence::importPalettes(wad, size);
        for (int k = 0; k < palettes.size(); k++)
        {
            delete palettes.get(k);
        }
        break;
    }
    case DoomLumpKinds::COLOR_MAPS:
        delete DoomColorMapPersistence::importColorMaps(wad, size);
        break;
    case DoomLumpKinds::TEXT_SCREEN:
        delete DoomTextScreenPersistence::importTextScreen(wad, size);
        break;
    case DoomLumpKinds::TEXTURE_DEFINITIONS:
        DoomTextureDefinitionPersistence::importTextureDefinitions(wad, size, patchNames);
        break;
    case DoomLumpKinds::PATCH_NAMES:
        patchNames.addAll(DoomTextureDefinitionPersistence::importPatchNames(wad, size));
        break;
    case DoomLumpKinds::FLAT:
        DoomPicturePersistence::importFlat(wad, size);
        break;
    case DoomLumpKinds::SOUND:
        delete DmxSoundPersistence::importSound(wad, size);
        break;
    case DoomLumpKinds::PC_SPEAKER_SOUND:
        delete DmxPcSpeakerPersistence::importSound(wad, size);
        break;
    case DoomLumpKinds::MUSIC:
    {
        MusPersistence reader;
        delete reader.importMus(wad, size);
        break;
    }
    case DoomLumpKinds::DEMO:
        delete DoomDemoPersistence::importDemo(wad, size);
        break;
    case DoomLumpKinds::INSTRUMENT_BANK:
        delete DmxInstrumentBankPersistence::importInstrumentBank(wad, size);
        break;
    case DoomLumpKinds::GUS_PATCHES:
        delete DmxGusPatchMapPersistence::importPatchMap(wad, size, DmxGusPatchMapPersistence::WHOLE_MEMORY);
        break;
    default:
        DoomPicturePersistence::importPicture(wad, size);
        break;
    }
}

int DoomWadPersistence::seekMapLump(PersistenceElement &wad, const WadDirectory &directory, int marker, int distance)
{
    const WadLump &lump = directory.getLump(marker + distance);
    seek(wad, lump.getPosition());
    return lump.getSize();
}

void DoomWadPersistence::importMapLumps(PersistenceElement &wad, const WadDirectory &directory, int marker)
{
    if (!DoomMapPersistence::isMapMarker(directory, marker))
    {
        throw java::IOException(java::String("DoomWadPersistence: no map at lump ") +
                                java::String::valueOf(static_cast<long>(marker)));
    }
    const int behavior = marker + DoomMapPersistence::BEHAVIOR_LUMP;
    if (behavior < directory.getLumpCount() && directory.getLump(behavior).getName().equalsIgnoreCase("BEHAVIOR"))
    {
        throw java::IOException(java::String("DoomWadPersistence: ") + directory.getLump(marker).getName() +
                                " is a map of Hexen");
    }
    DoomMapPersistence::importThings(wad, seekMapLump(wad, directory, marker, DoomMapPersistence::THINGS_LUMP));
    PersistenceLabel *geometryLabel = wad.startLabel(GEOMETRY_TYPE, GEOMETRY);
    DoomMapPersistence::importLineDefs(wad, seekMapLump(wad, directory, marker, DoomMapPersistence::LINE_DEFS_LUMP));
    DoomMapPersistence::importSideDefs(wad, seekMapLump(wad, directory, marker, DoomMapPersistence::SIDE_DEFS_LUMP));
    DoomMapPersistence::importVertices(wad, seekMapLump(wad, directory, marker, DoomMapPersistence::VERTEXES_LUMP));
    const java::ArrayList<DoomSector> sectors =
        DoomMapPersistence::importSectors(wad, seekMapLump(wad, directory, marker, DoomMapPersistence::SECTORS_LUMP));
    wad.endLabel(geometryLabel);
    PersistenceLabel *bspLabel = wad.startLabel(BSP_2D_TYPE, BSP_2D);
    DoomMapPersistence::importSegs(wad, seekMapLump(wad, directory, marker, DoomMapPersistence::SEGS_LUMP));
    DoomMapPersistence::importSubSectors(wad,
                                         seekMapLump(wad, directory, marker, DoomMapPersistence::SUB_SECTORS_LUMP));
    DoomMapPersistence::importNodes(wad, seekMapLump(wad, directory, marker, DoomMapPersistence::NODES_LUMP));
    wad.endLabel(bspLabel);
    DoomMapPersistence::importReject(wad, seekMapLump(wad, directory, marker, DoomMapPersistence::REJECT_LUMP),
                                     sectors.size());
    DoomMapPersistence::importBlockMap(wad,
                                       seekMapLump(wad, directory, marker, DoomMapPersistence::BLOCK_MAP_LUMP));
}
