#include <gtest/gtest.h>
#include <cstring>

#include "java/io/IOException.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/MonitoredPersistenceElement.h"
#include "vsdk/toolkit/io/geometry/doom/wad/WadArchivePersistence.h"
#include "vsdk/toolkit/io/image/doom/DoomTextureDefinitionPersistence.h"
#include "vsdk/toolkit/io/geometry/doom/wad/DoomTestWads.h"

/// Writes each label with its name, its type or its text, and each read with its size and its place
class ReadLog : public PersistenceEventSink
{
  private:
    bool types;

  public:
    java::String read;

    explicit ReadLog(bool inTypes)
        : types(inTypes), read()
    {
    }

    void accept(const PersistenceEvent &e) override
    {
        if (e.operation == PERSISTENCE_OP_LABEL_START)
        {
            read = types ? read + e.labelName + ":" + e.labelType + "@" + java::String::valueOf(e.offset) + " "
                         : read + e.labelName + "( ";
        }
        else if (e.operation == PERSISTENCE_OP_LABEL_END)
        {
            if (!types)
            {
                read = e.value.isEmpty() ? read + ") " : read + "'" + e.value + "' ) ";
            }
        }
        else if (e.operation == PERSISTENCE_OP_READ)
        {
            read = read + java::String::valueOf(e.length) + "@" + java::String::valueOf(e.offset) + " ";
        }
        else
        {
            read = read + PersistenceEvent::operationName(e.operation) + " ";
        }
    }
};

/**
The tests of DoomTextureDefinitionPersistence, with their helpers.
*/
class DoomTextureDefinitionPersistenceTest : public ::testing::Test
{
  protected:
    static void addShort(java::ArrayList<unsigned char> &bytes, int value);

    static void addInt(java::ArrayList<unsigned char> &bytes, int value);

    static void addName(java::ArrayList<unsigned char> &bytes, const char *name);

    /**
    A TEXTURE1 of Doom with the texture WALL of 16 x 8 and a patch at (-2, 1),
    the patch of the index of PNAMES
    */
    static java::ArrayList<unsigned char> oneTexture(int patch);

    /**
    A TEXTURE1 of Strife with a texture of one patch and another of two: its records have no unused fields
    */
    static java::ArrayList<unsigned char> texturesOfStrife();

    static java::ArrayList<DoomTextureDefinition> importDefinitions(const java::ArrayList<unsigned char> &bytes,
                                                                    const DoomPatchNames &patchNames);

    /**
    The definition of the name in TEXTURE1 of a WAD file of the tests; its name is empty when the file is not there
    */
    static DoomTextureDefinition findDefinition(const char *fileName, const char *name);
};

void DoomTextureDefinitionPersistenceTest::addShort(java::ArrayList<unsigned char> &bytes, int value)
{
    bytes.add(static_cast<unsigned char>(value & 0xff));
    bytes.add(static_cast<unsigned char>((value >> 8) & 0xff));
}

void DoomTextureDefinitionPersistenceTest::addInt(java::ArrayList<unsigned char> &bytes, int value)
{
    addShort(bytes, value & 0xffff);
    addShort(bytes, (value >> 16) & 0xffff);
}

void DoomTextureDefinitionPersistenceTest::addName(java::ArrayList<unsigned char> &bytes, const char *name)
{
    for (int i = 0; i < 8; i++)
    {
        bytes.add(static_cast<unsigned char>(i < static_cast<int>(strlen(name)) ? name[i] : 0));
    }
}

java::ArrayList<unsigned char> DoomTextureDefinitionPersistenceTest::oneTexture(int patch)
{
    java::ArrayList<unsigned char> bytes;
    addInt(bytes, 1);
    addInt(bytes, 8);
    addName(bytes, "WALL");
    addInt(bytes, 0);
    addShort(bytes, 16);
    addShort(bytes, 8);
    addInt(bytes, 0);
    addShort(bytes, 1);
    addShort(bytes, -2);
    addShort(bytes, 1);
    addShort(bytes, patch);
    addShort(bytes, 1);
    addShort(bytes, 0);
    return bytes;
}

java::ArrayList<unsigned char> DoomTextureDefinitionPersistenceTest::texturesOfStrife()
{
    java::ArrayList<unsigned char> bytes;
    addInt(bytes, 2);
    addInt(bytes, 12);
    addInt(bytes, 36);
    for (int i = 1; i <= 2; i++)
    {
        addName(bytes, i == 1 ? "BRKGRY01" : "BRKGRY02");
        addInt(bytes, 0);
        addShort(bytes, 64);
        addShort(bytes, 128);
        addShort(bytes, i);
        for (int p = 0; p < i; p++)
        {
            addShort(bytes, 8 * p);
            addShort(bytes, 0);
            addShort(bytes, p);
        }
    }
    return bytes;
}

java::ArrayList<DoomTextureDefinition>
DoomTextureDefinitionPersistenceTest::importDefinitions(const java::ArrayList<unsigned char> &bytes,
                                                         const DoomPatchNames &patchNames)
{
    FilePersistenceElement *in = FilePersistenceElement::ofBytes(&bytes.get(0), static_cast<int>(bytes.size()));
    try
    {
        const java::ArrayList<DoomTextureDefinition> definitions =
            DoomTextureDefinitionPersistence::importTextureDefinitions(*in, static_cast<int>(bytes.size()), patchNames);
        delete in;
        return definitions;
    }
    catch (...)
    {
        delete in;
        throw;
    }
}

DoomTextureDefinition DoomTextureDefinitionPersistenceTest::findDefinition(const char *fileName, const char *name)
{
    const java::String path = DoomTestWads::pathOf(fileName);
    FilePersistenceElement *in = FilePersistenceElement::open(path.c_str(), FilePersistenceElement::OPEN_READ);
    if (in == nullptr)
    {
        return DoomTextureDefinition();
    }
    const WadDirectory directory = WadArchivePersistence::importDirectory(*in);
    const WadLump &pnames = directory.getLump(directory.findLump("PNAMES"));
    in->seek(pnames.getPosition());
    const DoomPatchNames names =
        DoomTextureDefinitionPersistence::importPatchNames(*in, pnames.getSize());
    const WadLump &texture1 = directory.getLump(directory.findLump("TEXTURE1"));
    in->seek(texture1.getPosition());
    const java::ArrayList<DoomTextureDefinition> definitions =
        DoomTextureDefinitionPersistence::importTextureDefinitions(*in, texture1.getSize(), names);
    in->close();
    delete in;
    for (int i = 0; i < definitions.size(); i++)
    {
        if (definitions.get(i).getName().equals(name))
        {
            return definitions.get(i);
        }
    }
    return DoomTextureDefinition(java::String("not found"), 0, 0, java::ArrayList<DoomPatchPlacement>());
}

TEST_F(DoomTextureDefinitionPersistenceTest, ReadsTheNamesOfThePatches)
{
    // Arrange
    java::ArrayList<unsigned char> bytes;
    addInt(bytes, 2);
    addName(bytes, "WALL00_1");
    addName(bytes, "DOOR2");
    FilePersistenceElement *in = FilePersistenceElement::ofBytes(&bytes.get(0), static_cast<int>(bytes.size()));

    // Action
    const DoomPatchNames names =
        DoomTextureDefinitionPersistence::importPatchNames(*in, static_cast<int>(bytes.size()));
    delete in;

    // Assert
    ASSERT_EQ(2, names.getCount());
    EXPECT_STREQ("WALL00_1", names.getName(0).c_str());
    EXPECT_STREQ("DOOR2", names.getName(1).c_str());
}

TEST_F(DoomTextureDefinitionPersistenceTest, LabelsTheCountAndTheNamesOfThePatches)
{
    // Arrange
    java::ArrayList<unsigned char> bytes;
    addInt(bytes, 2);
    addName(bytes, "WALL00_1");
    addName(bytes, "DOOR2");
    FilePersistenceElement *file = FilePersistenceElement::ofBytes(&bytes.get(0), static_cast<int>(bytes.size()));
    ReadLog log(true);
    MonitoredPersistenceElement in(file, &log);

    // Action
    DoomTextureDefinitionPersistence::importPatchNames(in, static_cast<int>(bytes.size()));
    delete file;

    // Assert: the count alone, and then one read for each name
    EXPECT_STREQ("patchNames:vsdk.toolkit.media.doom.DoomPatchNames@0 4@0 names:java.lang.String[]@4 8@4 8@12 ",
                 log.read.c_str());
}

TEST_F(DoomTextureDefinitionPersistenceTest, ATableWithoutTheNamesThatItCountsIsNotRead)
{
    // Arrange: three names counted and one there, and a count that is no signed integer
    const int counts[] = { 3, -1 };

    for (int i = 0; i < 2; i++)
    {
        java::ArrayList<unsigned char> bytes;
        addInt(bytes, counts[i]);
        addName(bytes, "WALL00_1");
        FilePersistenceElement *in = FilePersistenceElement::ofBytes(&bytes.get(0), static_cast<int>(bytes.size()));

        // Action
        java::String message;
        try
        {
            DoomTextureDefinitionPersistence::importPatchNames(*in, static_cast<int>(bytes.size()));
        }
        catch (const java::IOException &e)
        {
            message = e.getMessage();
        }
        delete in;

        // Assert
        EXPECT_STREQ("DoomTextureDefinitionPersistence: the count of patch names is not valid", message.c_str());
    }
}

TEST_F(DoomTextureDefinitionPersistenceTest, ReadsATextureAndItsPatches)
{
    // Arrange
    DoomPatchNames patchNames;
    patchNames.add("FIRST");
    patchNames.add("SECOND");

    // Action
    const java::ArrayList<DoomTextureDefinition> definitions = importDefinitions(oneTexture(1), patchNames);

    // Assert
    ASSERT_EQ(1, definitions.size());
    const DoomTextureDefinition &wall = definitions.get(0);
    EXPECT_STREQ("WALL", wall.getName().c_str());
    EXPECT_EQ(16, wall.getWidth());
    EXPECT_EQ(8, wall.getHeight());
    ASSERT_EQ(1, wall.getPatches().size());
    EXPECT_STREQ("SECOND", wall.getPatches().get(0).getPatchName().c_str());
    EXPECT_EQ(1, wall.getPatches().get(0).getPatchIndex());
    EXPECT_EQ(-2, wall.getPatches().get(0).getOriginX());
    EXPECT_EQ(1, wall.getPatches().get(0).getOriginY());
}

TEST_F(DoomTextureDefinitionPersistenceTest, LabelsEachFieldAndTellsTheNameOfTheIndexOfAPatch)
{
    // Arrange
    DoomPatchNames patchNames;
    patchNames.add("FIRST");
    patchNames.add("SECOND");
    const java::ArrayList<unsigned char> bytes = oneTexture(1);
    FilePersistenceElement *file = FilePersistenceElement::ofBytes(&bytes.get(0), static_cast<int>(bytes.size()));
    ReadLog log(false);
    MonitoredPersistenceElement in(file, &log);

    // Action
    DoomTextureDefinitionPersistence::importTextureDefinitions(in, static_cast<int>(bytes.size()), patchNames);
    delete file;

    // Assert: every field is one read, and nothing is sought
    EXPECT_STREQ("textureDefinitions( 4@0 offsets( 4@4 ) textures( texture( 8@8 4@16 2@20 2@22 4@24 2@28 "
                 "patches( patch( 2@30 2@32 patchIndex( 2@34 '1: SECOND' ) 2@36 2@38 'SECOND at (-2, 1)' ) ) ) ) ) ",
                 log.read.c_str());
}

TEST_F(DoomTextureDefinitionPersistenceTest, ReadsTheTexturesOfStrife)
{
    // Arrange
    DoomPatchNames patchNames;
    patchNames.add("FIRST");
    patchNames.add("SECOND");

    // Action
    const java::ArrayList<DoomTextureDefinition> definitions = importDefinitions(texturesOfStrife(), patchNames);

    // Assert
    ASSERT_EQ(2, definitions.size());
    EXPECT_STREQ("BRKGRY02", definitions.get(1).getName().c_str());
    EXPECT_EQ(128, definitions.get(1).getHeight());
    ASSERT_EQ(2, definitions.get(1).getPatches().size());
    EXPECT_EQ(8, definitions.get(1).getPatches().get(1).getOriginX());
    EXPECT_STREQ("SECOND", definitions.get(1).getPatches().get(1).getPatchName().c_str());
}

TEST_F(DoomTextureDefinitionPersistenceTest, ATextureOrAPatchOutOfTheLumpIsNotRead)
{
    // Arrange: a texture after the end, and a texture with more patches than the lump
    java::ArrayList<unsigned char> lumps[2] = { oneTexture(0), oneTexture(0) };
    lumps[0].set(4, 40);
    lumps[1].set(28, 2);
    const char *const expected[] = {
        "DoomTextureDefinitionPersistence: a texture is out of the lump",
        "DoomTextureDefinitionPersistence: a texture has patches out of the lump"
    };
    DoomPatchNames patchNames;
    patchNames.add("FIRST");

    for (int i = 0; i < 2; i++)
    {
        // Action
        java::String message;
        try
        {
            importDefinitions(lumps[i], patchNames);
        }
        catch (const java::IOException &e)
        {
            message = e.getMessage();
        }

        // Assert
        EXPECT_STREQ(expected[i], message.c_str());
    }
}

TEST_F(DoomTextureDefinitionPersistenceTest, ATextureWhosePatchIsNotInPnamesIsNotRead)
{
    // Arrange
    DoomPatchNames patchNames;
    patchNames.add("FIRST");

    // Action
    java::String message;
    try
    {
        importDefinitions(oneTexture(5), patchNames);
    }
    catch (const java::IOException &e)
    {
        message = e.getMessage();
    }

    // Assert
    EXPECT_STREQ("DoomTextureDefinitionPersistence: a texture refers to a patch that PNAMES has not", message.c_str());
}

TEST_F(DoomTextureDefinitionPersistenceTest, ReadsATextureOfDoom)
{
    // Arrange and action
    const DoomTextureDefinition doom = findDefinition("doom.wad", "STARTAN3");
    if (doom.getName().isEmpty())
    {
        GTEST_SKIP() << DoomTestWads::notFound("doom.wad").c_str();
    }

    // Assert
    EXPECT_EQ(128, doom.getWidth());
    EXPECT_EQ(128, doom.getHeight());
    EXPECT_EQ(2, doom.getPatches().size());
}
