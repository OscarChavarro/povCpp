#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/geometry/doom/wad/WadArchivePersistence.h"
#include "vsdk/toolkit/io/geometry/doom/DoomMapPersistence.h"
#include "vsdk/toolkit/io/image/doom/DoomMapMediaPersistence.h"
#include "vsdk/toolkit/media/RGBColorPalette.h"
#include "vsdk/toolkit/io/geometry/doom/wad/DoomTestWads.h"

/**
The tests of DoomMapMediaPersistence, with their helpers.
*/
class DoomMapMediaPersistenceTest : public ::testing::Test
{
  protected:
    /**
    The media of a map of a WAD file of the tests, or null when the file is not there
    */
    static DoomMapMedia *importMedia(const char *fileName, const char *mapName, const DoomSkyBackground &sky);

    /**
    The count of names whose picture is empty
    */
    static int countEmpty(const DoomMapMedia &media, bool textures);

    /**
    A directory of lumps of the names, with no data
    */
    static WadDirectory directoryOf(const char *const *names, int count);
};

DoomMapMedia *DoomMapMediaPersistenceTest::importMedia(const char *fileName, const char *mapName,
                                                        const DoomSkyBackground &sky)
{
    const java::String path = DoomTestWads::pathOf(fileName);
    FilePersistenceElement *in = FilePersistenceElement::open(path.c_str(), FilePersistenceElement::OPEN_READ);
    if (in == nullptr)
    {
        return nullptr;
    }
    const WadDirectory directory = WadArchivePersistence::importDirectory(*in);
    const DoomMap map = DoomMapPersistence::importMap(*in, directory, directory.findLump(mapName), sky);
    DoomMapMedia *media = DoomMapMediaPersistence::importMedia(*in, directory, map);
    in->close();
    delete in;
    return media;
}

int DoomMapMediaPersistenceTest::countEmpty(const DoomMapMedia &media, bool textures)
{
    const java::ArrayList<java::String> &names = textures ? media.getTextureNames() : media.getFlatNames();
    int count = 0;
    for (int i = 0; i < names.size(); i++)
    {
        if ((textures ? media.getTexture(names.get(i)) : media.getFlat(names.get(i))).isEmpty())
        {
            count++;
        }
    }
    return count;
}

WadDirectory DoomMapMediaPersistenceTest::directoryOf(const char *const *names, int count)
{
    java::ArrayList<WadLump> lumps;
    for (int i = 0; i < count; i++)
    {
        lumps.add(WadLump(names[i], 0, 0));
    }
    return WadDirectory("IWAD", lumps);
}

TEST_F(DoomMapMediaPersistenceTest, TheIndexOfTheFlatsKeepsTheLastFlatOfEachName)
{
    // Arrange: a flat in the IWAD, another one outside of the markers, and a PWAD that replaces the first one
    const char *const names[] = { "F_START", "FLOOR1", "nukage1", "F_END", "OUTSIDE", "FF_START", "floor1", "FF_END" };
    const WadDirectory directory = directoryOf(names, 8);

    // Act
    const java::HashMap<java::String, int> flats = DoomMapMediaPersistence::indexFlats(directory);

    // Assert
    EXPECT_EQ(2, flats.size());
    EXPECT_EQ(6, flats.getOrDefault("FLOOR1", -1));
    EXPECT_EQ(2, flats.getOrDefault("NUKAGE1", -1));
    EXPECT_EQ(-1, flats.getOrDefault("OUTSIDE", -1));
    EXPECT_EQ(-1, flats.getOrDefault("F_START", -1));
}

TEST_F(DoomMapMediaPersistenceTest, ReadsTheTexturesTheFlatsAndTheSkyOfAMap)
{
    // Arrange and action
    DoomMapMedia *media = importMedia("doom.wad", "E1M1", DoomSkyBackground("F_SKY1", "SKY1"));
    if (media == nullptr)
    {
        GTEST_SKIP() << DoomTestWads::notFound("doom.wad").c_str();
    }

    // Assert: every texture and flat is there, without the flat of the sky;
    // the bars of BRNBIGL show what is behind them; names are found without case
    EXPECT_EQ(34, media->getTextureNames().size());
    EXPECT_EQ(0, countEmpty(*media, true));
    EXPECT_EQ(0, countEmpty(*media, false));
    EXPECT_TRUE(media->getFlat("F_SKY1").isEmpty());
    EXPECT_EQ(64, media->getFlat("nukage3").getWidth());
    EXPECT_EQ(128, media->getTexture("STARTAN3").getWidth());
    EXPECT_FALSE(media->getTexture("STARTAN3").hasTransparency());
    EXPECT_TRUE(media->getTexture("BRNBIGL").hasTransparency());
    EXPECT_TRUE(media->getTexture("-").isEmpty());
    EXPECT_EQ(256, media->getSky().getWidth());
    EXPECT_EQ(128, media->getSky().getHeight());
    EXPECT_EQ(256, media->getPalette().size());
    delete media;
}

TEST_F(DoomMapMediaPersistenceTest, ReadsAllTheFramesOfTheAnimationsOfAMap)
{
    // Arrange and action: E1M1 names only NUKAGE3, and E1M2 only SLADRIP2
    DoomMapMedia *first = importMedia("doom.wad", "E1M1", DoomSkyBackground("F_SKY1", "SKY1"));
    DoomMapMedia *second = importMedia("doom.wad", "E1M2", DoomSkyBackground("F_SKY1", "SKY1"));
    if (first == nullptr || second == nullptr)
    {
        GTEST_SKIP() << DoomTestWads::notFound("doom.wad").c_str();
    }

    // Assert
    EXPECT_EQ(1, first->getAnimations().size());
    const DoomPictureAnimation *nukage = first->findAnimation("NUKAGE3", true);
    ASSERT_NE(nukage, nullptr);
    EXPECT_EQ(3, nukage->getNames().size());
    EXPECT_STREQ("NUKAGE1", nukage->getNameAt("NUKAGE3", 8).c_str());
    EXPECT_FALSE(first->getFlat("NUKAGE1").isEmpty());
    EXPECT_FALSE(first->getFlat("NUKAGE2").isEmpty());
    EXPECT_EQ(first->findAnimation("NUKAGE3", false), nullptr);
    EXPECT_EQ(first->findAnimation("STARTAN3", false), nullptr);
    const DoomPictureAnimation *sladrip = second->findAnimation("SLADRIP2", false);
    ASSERT_NE(sladrip, nullptr);
    EXPECT_STREQ("SLADRIP3", sladrip->getNameAt("SLADRIP2", 8).c_str());
    EXPECT_FALSE(second->getTexture("SLADRIP1").isEmpty());
    delete first;
    delete second;
}
