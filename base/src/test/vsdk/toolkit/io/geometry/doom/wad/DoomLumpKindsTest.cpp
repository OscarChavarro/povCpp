#include <gtest/gtest.h>

#include "java/io/IOException.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/geometry/doom/wad/DoomLumpKinds.h"
#include "vsdk/toolkit/io/geometry/doom/wad/WadArchivePersistence.h"
#include "vsdk/toolkit/io/geometry/doom/DoomMapPersistence.h"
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
#include "vsdk/toolkit/media/doom/DoomColorMaps.h"
#include "vsdk/toolkit/media/doom/DoomTextScreen.h"
#include "vsdk/toolkit/media/RGBColorPalette.h"
#include "vsdk/toolkit/media/music/MidiSequence.h"
#include "vsdk/toolkit/media/music/synthesis/FmInstrumentBank.h"
#include "vsdk/toolkit/media/music/synthesis/SampledInstrumentMap.h"
#include "vsdk/toolkit/media/sound/PcSpeakerSound.h"
#include "vsdk/toolkit/media/sound/PcmSound.h"
#include "vsdk/toolkit/io/geometry/doom/wad/DoomTestWads.h"

/**
The tests of DoomLumpKinds, with their helpers.
*/
class DoomLumpKindsTest : public ::testing::Test
{
  protected:
    static WadDirectory directoryOf(const char *const *names, int count);

    /**
    Whether the reader of the kind reads the lump: the maps with the lumps that follow them, the textures with the
    names of the patches. The markers and the lumps of the maps are read by nothing.
    */
    static bool readLump(PersistenceElement &wad, const WadDirectory &directory, int index, int kind,
                         const DoomPatchNames &patchNames);

    /**
    Deletes the object and says whether there was one
    */
    template <typename T>
    static bool exists(T *object);
};

WadDirectory DoomLumpKindsTest::directoryOf(const char *const *names, int count)
{
    java::ArrayList<WadLump> lumps;
    for (int i = 0; i < count; i++)
    {
        lumps.add(WadLump(names[i], 0, 0));
    }
    return WadDirectory("IWAD", lumps);
}

template <typename T>
bool DoomLumpKindsTest::exists(T *object)
{
    const bool found = object != nullptr;
    delete object;
    return found;
}

bool DoomLumpKindsTest::readLump(PersistenceElement &wad, const WadDirectory &directory, int index, int kind,
                                  const DoomPatchNames &patchNames)
{
    const WadLump &lump = directory.getLump(index);
    if (kind == DoomLumpKinds::MAP)
    {
        const DoomMap map = DoomMapPersistence::importMap(wad, directory, index, DoomSkyBackground("F_SKY1", "SKY1"));
        return map.getName().equals(lump.getName());
    }
    if (kind == DoomLumpKinds::MARKER || kind == DoomLumpKinds::MAP_DATA)
    {
        return true;
    }
    wad.seek(lump.getPosition());
    const int size = lump.getSize();
    switch (kind)
    {
        case DoomLumpKinds::PALETTE:
            return exists(DoomPalettePersistence::importPalette(wad, size));
        case DoomLumpKinds::COLOR_MAPS:
            return exists(DoomColorMapPersistence::importColorMaps(wad, size));
        case DoomLumpKinds::TEXT_SCREEN:
            return exists(DoomTextScreenPersistence::importTextScreen(wad, size));
        case DoomLumpKinds::TEXTURE_DEFINITIONS:
            return DoomTextureDefinitionPersistence::importTextureDefinitions(wad, size, patchNames).size() > 0;
        case DoomLumpKinds::PATCH_NAMES:
            return DoomTextureDefinitionPersistence::importPatchNames(wad, size).getCount() > 0;
        case DoomLumpKinds::FLAT:
            return !DoomPicturePersistence::importFlat(wad, size).isEmpty();
        case DoomLumpKinds::SPRITE:
        case DoomLumpKinds::WALL_PATCH:
        case DoomLumpKinds::PICTURE:
        case DoomLumpKinds::HUD_PICTURE:
        case DoomLumpKinds::GUI_PICTURE:
        case DoomLumpKinds::FONT_PICTURE:
            return !DoomPicturePersistence::importPicture(wad, size).isEmpty();
        case DoomLumpKinds::SOUND:
            return exists(DmxSoundPersistence::importSound(wad, size));
        case DoomLumpKinds::PC_SPEAKER_SOUND:
            return exists(DmxPcSpeakerPersistence::importSound(wad, size));
        case DoomLumpKinds::MUSIC:
        {
            MusPersistence reader;
            return exists(reader.importMus(wad, size));
        }
        case DoomLumpKinds::DEMO:
            // The demos are the commands of a game, whose reader is not in VITRAL
            return size > 0;
        case DoomLumpKinds::INSTRUMENT_BANK:
            return exists(DmxInstrumentBankPersistence::importInstrumentBank(wad, size));
        case DoomLumpKinds::GUS_PATCHES:
            return exists(DmxGusPatchMapPersistence::importPatchMap(wad, size,
                                                                    DmxGusPatchMapPersistence::WHOLE_MEMORY));
        default:
            return false;
    }
}

TEST_F(DoomLumpKindsTest, ClassifiesTheLumpsByTheirNamesAndTheirPlaces)
{
    // Arrange: a map, the flats with a section inside, the sprites, and lumps with names
    const char *const names[] = { "PLAYPAL", "E1M1", "THINGS", "BLOCKMAP", "DEMO1", "F_START", "F1_START",
                                  "FLOOR0_1", "F1_END", "F_END", "S_START", "TROOA1", "S_END", "DSPISTOL",
                                  "DPPISTOL", "D_E1M1", "THINGS", "TITLEPIC", "MAP01", "SEGS", "GENMIDI",
                                  "DMXGUS", "ENDOOM", "COLORMAP", "TEXTURE2", "PNAMES", "STBAR",
                                  "M_DOOM", "WIMAP0", "END0", "ENDPIC", "STCFN065", "CREDIT", "HELP1",
                                  "INTERPIC", "VICTORY2", "PFUB1", "PFUB2", "AMMNUM0", "BRDR_TL" };
    const int count = sizeof(names) / sizeof(names[0]);
    const WadDirectory directory = directoryOf(names, count);

    // Action
    const java::ArrayList<int> kinds = DoomLumpKinds::classify(directory);

    // Assert: a THINGS after other lumps than a map is a picture
    const int expected[] = { DoomLumpKinds::PALETTE, DoomLumpKinds::MAP, DoomLumpKinds::MAP_DATA,
                             DoomLumpKinds::MAP_DATA, DoomLumpKinds::DEMO, DoomLumpKinds::MARKER,
                             DoomLumpKinds::MARKER, DoomLumpKinds::FLAT, DoomLumpKinds::MARKER,
                             DoomLumpKinds::MARKER, DoomLumpKinds::MARKER, DoomLumpKinds::SPRITE,
                             DoomLumpKinds::MARKER, DoomLumpKinds::SOUND, DoomLumpKinds::PC_SPEAKER_SOUND,
                             DoomLumpKinds::MUSIC, DoomLumpKinds::PICTURE, DoomLumpKinds::GUI_PICTURE,
                             DoomLumpKinds::MAP, DoomLumpKinds::MAP_DATA, DoomLumpKinds::INSTRUMENT_BANK,
                             DoomLumpKinds::GUS_PATCHES, DoomLumpKinds::TEXT_SCREEN, DoomLumpKinds::COLOR_MAPS,
                             DoomLumpKinds::TEXTURE_DEFINITIONS, DoomLumpKinds::PATCH_NAMES,
                             DoomLumpKinds::HUD_PICTURE, DoomLumpKinds::GUI_PICTURE, DoomLumpKinds::GUI_PICTURE,
                             DoomLumpKinds::GUI_PICTURE, DoomLumpKinds::GUI_PICTURE, DoomLumpKinds::FONT_PICTURE,
                             DoomLumpKinds::GUI_PICTURE, DoomLumpKinds::GUI_PICTURE, DoomLumpKinds::GUI_PICTURE,
                             DoomLumpKinds::GUI_PICTURE, DoomLumpKinds::GUI_PICTURE, DoomLumpKinds::GUI_PICTURE,
                             DoomLumpKinds::GUI_PICTURE, DoomLumpKinds::GUI_PICTURE };
    ASSERT_EQ(count, kinds.size());
    for (int i = 0; i < count; i++)
    {
        EXPECT_EQ(expected[i], kinds.get(i)) << names[i] << " is " << DoomLumpKinds::getName(kinds.get(i)).c_str();
    }
    EXPECT_TRUE(DoomLumpKinds::getName(DoomLumpKinds::PC_SPEAKER_SOUND).equals("pcSpeakerSound"));
}

TEST_F(DoomLumpKindsTest, EveryLumpOfTheIwadOfDoomIsReadByTheReaderOfItsKind)
{
    // Arrange
    const java::String path = DoomTestWads::pathOf("doom.wad");
    FilePersistenceElement *in = FilePersistenceElement::open(path.c_str(), FilePersistenceElement::OPEN_READ);
    if (in == nullptr)
    {
        GTEST_SKIP() << DoomTestWads::notFound("doom.wad").c_str();
    }
    const WadDirectory directory = WadArchivePersistence::importDirectory(*in);
    const WadLump &pnames = directory.getLump(directory.findLump("PNAMES"));
    in->seek(pnames.getPosition());
    const DoomPatchNames patchNames =
        DoomTextureDefinitionPersistence::importPatchNames(*in, pnames.getSize());

    // Action
    const java::ArrayList<int> kinds = DoomLumpKinds::classify(directory);
    int counts[DoomLumpKinds::KINDS] = {};
    java::String notRead;
    for (int i = 0; i < directory.getLumpCount(); i++)
    {
        bool read = false;
        try
        {
            read = readLump(*in, directory, i, kinds.get(i), patchNames);
        }
        catch (const java::IOException &)
        {
            read = false;
        }
        if (read)
        {
            counts[kinds.get(i)]++;
        }
        else
        {
            notRead += directory.getLump(i).getName() + " (" + DoomLumpKinds::getName(kinds.get(i)) + ") ";
        }
    }
    in->close();
    delete in;

    // Assert: the IWAD of Doom has lumps of every kind but pictures without a kind of their own, all of them read
    EXPECT_TRUE(notRead.isEmpty()) << notRead.c_str();
    for (int kind = 0; kind < DoomLumpKinds::KINDS; kind++)
    {
        if (kind != DoomLumpKinds::PICTURE)
        {
            EXPECT_GT(counts[kind], 0) << DoomLumpKinds::getName(kind).c_str();
        }
    }
    EXPECT_EQ(0, counts[DoomLumpKinds::PICTURE]);
    EXPECT_EQ(1, counts[DoomLumpKinds::PALETTE]);
    EXPECT_EQ(10 * counts[DoomLumpKinds::MAP], counts[DoomLumpKinds::MAP_DATA]);
}
