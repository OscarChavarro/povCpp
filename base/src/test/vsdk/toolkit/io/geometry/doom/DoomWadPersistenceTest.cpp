#include <gtest/gtest.h>

#include <cstring>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/MonitoredPersistenceElement.h"
#include "vsdk/toolkit/io/geometry/doom/DoomWadPersistence.h"

/*
C++ counterpart of Java's `DoomWadPersistenceTest`.
*/
namespace
{

const int HEADER_SIZE = 12;
const int LUMP_SIZE = 4;

void addInt(java::ArrayList<unsigned char> &bytes, int value)
{
    for (int i = 0; i < 4; i++)
    {
        bytes.add(static_cast<unsigned char>((value >> (8 * i)) & 0xff));
    }
}

void addText(java::ArrayList<unsigned char> &bytes, const char *text, int size)
{
    const int length = static_cast<int>(strlen(text));
    for (int i = 0; i < size; i++)
    {
        bytes.add(static_cast<unsigned char>(i < length ? text[i] : 0));
    }
}

/**
A WAD whose lumps are one integer 0: a table that counts no elements
*/
java::ArrayList<unsigned char> wadOf(const char *const *names, int count)
{
    java::ArrayList<unsigned char> bytes;
    addText(bytes, "PWAD", 4);
    addInt(bytes, count);
    addInt(bytes, HEADER_SIZE + LUMP_SIZE * count);
    for (int i = 0; i < count; i++)
    {
        addInt(bytes, 0);
    }
    for (int i = 0; i < count; i++)
    {
        addInt(bytes, HEADER_SIZE + LUMP_SIZE * i);
        addInt(bytes, LUMP_SIZE);
        addText(bytes, names[i], 8);
    }
    return bytes;
}

/**
Writes the folders and the lumps of contents, in the order in which they are read, each one after the > of its depth
*/
class ContentsLog : public PersistenceEventSink
{
  private:
    // The labels of contents and of its folders, with their depths
    java::ArrayList<int> labels;
    java::ArrayList<int> depths;

  public:
    java::String contents;

    void accept(const PersistenceEvent &e) override
    {
        if (e.operation != PERSISTENCE_OP_LABEL_START)
        {
            return;
        }
        const long parent = labels.indexOf(e.parentLabelId);
        if (e.labelName.equals("contents"))
        {
            labels.add(e.labelId);
            depths.add(0);
        }
        else if (parent >= 0 && depths.get(parent) < 2)
        {
            const int depth = depths.get(parent) + 1;
            labels.add(e.labelId);
            depths.add(depth);
            contents = contents + (depth == 1 ? ">" : ">>") + e.labelName + ":" + e.labelType + " ";
        }
    }
};

}

TEST(DoomWadPersistenceTest, PutsTheTablesOfThePatchesInAFolderAndReadsTheirNamesFirst)
{
    // Arrange
    const char *const names[] = { "TEXTURE1", "TEXTURE2", "PNAMES" };
    const java::ArrayList<unsigned char> wad = wadOf(names, 3);
    FilePersistenceElement *file = FilePersistenceElement::ofBytes(&wad.get(0), static_cast<int>(wad.size()));
    ContentsLog log;
    MonitoredPersistenceElement in(file, &log);

    // Action
    DoomWadPersistence::importWad(in);
    delete file;

    // Assert
    EXPECT_STREQ(">Patches:patchTables >>PNAMES:vsdk.toolkit.media.doom.DoomPatchNames "
                 ">>TEXTURE1:vsdk.toolkit.media.doom.DoomTextureDefinition[] "
                 ">>TEXTURE2:vsdk.toolkit.media.doom.DoomTextureDefinition[] ",
                 log.contents.c_str());
}
