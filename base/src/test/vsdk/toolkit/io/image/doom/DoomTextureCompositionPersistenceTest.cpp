#include <gtest/gtest.h>

#include "java/io/File.h"
#include "java/io/IOException.h"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/geometry/doom/wad/DoomTestWads.h"
#include "vsdk/toolkit/io/geometry/doom/wad/WadArchivePersistence.h"
#include "vsdk/toolkit/io/geometry/doom/wad/WadDirectory.h"
#include "vsdk/toolkit/io/image/doom/DoomTextureCompositionPersistence.h"
#include "vsdk/toolkit/media/doom/DoomTextureComposition.h"

/*
C++ counterpart of Java's `DoomTextureCompositionPersistenceTest`, over doom.wad. C++ port note: the compositions are
deleted after their checks.
*/
namespace {

/// A wall texture of doom.wad, owned by the caller, or null when the file is not there
DoomTextureComposition *importComposition(const char *lump, int texture)
{
    const java::String path = DoomTestWads::pathOf("doom.wad");
    FilePersistenceElement *in = FilePersistenceElement::open(path.c_str(), FilePersistenceElement::OPEN_READ);
    if (in == nullptr)
    {
        return nullptr;
    }
    DoomTextureComposition *composition = nullptr;
    try
    {
        const WadDirectory directory = WadArchivePersistence::importDirectory(*in);
        composition = DoomTextureCompositionPersistence::importComposition(*in, directory, lump, texture);
    }
    catch (...)
    {
        in->close();
        delete in;
        throw;
    }
    in->close();
    delete in;
    return composition;
}

bool hasDoomWad()
{
    return java::File(DoomTestWads::pathOf("doom.wad")).isFile();
}

}

TEST(DoomTextureCompositionPersistenceTest, ReadsATextureWithThePictureOfEachOfItsPatches)
{
    if (!hasDoomWad())
    {
        GTEST_SKIP() << DoomTestWads::notFound("doom.wad").c_str();
    }

    // Action
    DoomTextureComposition *door = importComposition("TEXTURE1", 1);

    // Assert: W13_1 is there four times
    ASSERT_NE(nullptr, door);
    EXPECT_STREQ("BIGDOOR1", door->getDefinition().getName().c_str());
    EXPECT_EQ(1, door->getIndex());
    EXPECT_EQ(128, door->getTexture().getWidth());
    EXPECT_EQ(96, door->getTexture().getHeight());
    EXPECT_EQ(5, door->getPatchCount());
    EXPECT_STREQ("DOOR2_1", door->getPlacement(2).getPatchName().c_str());
    EXPECT_EQ(2, door->getPlacement(2).getPatchIndex());
    EXPECT_EQ(17, door->getPlacement(2).getOriginX());
    EXPECT_EQ(96, door->getPatchPicture(2).getWidth());
    EXPECT_FALSE(door->getPatchPicture(4).isEmpty());
    EXPECT_EQ(door->getPatchPicture(0).getWidth(), door->getPatchPicture(4).getWidth());
    delete door;
}

TEST(DoomTextureCompositionPersistenceTest, ATextureThatTheLumpHasNotIsNotRead)
{
    if (!hasDoomWad())
    {
        GTEST_SKIP() << DoomTestWads::notFound("doom.wad").c_str();
    }

    // Action
    java::String message;
    try
    {
        delete importComposition("TEXTURE1", 125);
    }
    catch (const java::IOException &e)
    {
        message = e.getMessage();
    }

    // Assert
    EXPECT_STREQ("DoomTextureCompositionPersistence: TEXTURE1 has no texture 125", message.c_str());
}
