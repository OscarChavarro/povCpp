#include <gtest/gtest.h>

#include "java/io/IOException.h"
#include "java/io/File.h"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/geometry/doom/wad/DoomTestWads.h"
#include "vsdk/toolkit/io/geometry/doom/wad/WadArchivePersistence.h"
#include "vsdk/toolkit/io/geometry/doom/wad/WadDirectory.h"
#include "vsdk/toolkit/io/image/doom/DoomTextureLumpPersistence.h"
#include "vsdk/toolkit/media/doom/DoomTextureLump.h"

/*
C++ counterpart of Java's `DoomTextureLumpPersistenceTest`, over doom.wad. C++ port note: the textures are deleted
after their checks.
*/
namespace {

/// The texture of a lump of doom.wad, owned by the caller, or null when the file is not there
DoomTextureLump *importTexture(const char *lumpName)
{
    const java::String path = DoomTestWads::pathOf("doom.wad");
    FilePersistenceElement *in = FilePersistenceElement::open(path.c_str(), FilePersistenceElement::OPEN_READ);
    if (in == nullptr)
    {
        return nullptr;
    }
    DoomTextureLump *texture = nullptr;
    try
    {
        const WadDirectory directory = WadArchivePersistence::importDirectory(*in);
        texture = DoomTextureLumpPersistence::importTextureLump(*in, directory, directory.findLump(lumpName));
    }
    catch (...)
    {
        in->close();
        delete in;
        throw;
    }
    in->close();
    delete in;
    return texture;
}

bool hasDoomWad()
{
    return java::File(DoomTestWads::pathOf("doom.wad")).isFile();
}

}

TEST(DoomTextureLumpPersistenceTest, AnAnimatedFlatHasTheFramesOfItsAnimation)
{
    // Arrange and action
    DoomTextureLump *texture = importTexture("NUKAGE2");
    if (texture == nullptr)
    {
        GTEST_SKIP() << DoomTestWads::notFound("doom.wad").c_str();
    }

    // Assert
    EXPECT_EQ(DoomTextureLump::FLAT, texture->getKind());
    EXPECT_TRUE(texture->isAnimated());
    EXPECT_STREQ("NUKAGE", texture->getAnimationName().c_str());
    EXPECT_EQ(3, texture->getFrameCount());
    EXPECT_EQ(1, texture->getOwnFrame());
    EXPECT_STREQ("NUKAGE3", texture->getFrameName(2).c_str());
    EXPECT_EQ(64, texture->getWidth());
    EXPECT_EQ(64, texture->getHeight());
    EXPECT_EQ(4096, texture->getByteSize());
    delete texture;
}

TEST(DoomTextureLumpPersistenceTest, AnAnimatedPatchHasThePatchesOfTheTexturesOfItsAnimation)
{
    // Arrange and action
    DoomTextureLump *texture = importTexture("WALL57_3");
    if (texture == nullptr)
    {
        GTEST_SKIP() << DoomTestWads::notFound("doom.wad").c_str();
    }

    // Assert: SLADRIP1, 2 and 3 are made of WALL57_2, 3 and 4
    EXPECT_EQ(DoomTextureLump::WALL_PATCH, texture->getKind());
    EXPECT_TRUE(texture->isAnimated());
    EXPECT_STREQ("SLADRIP", texture->getAnimationName().c_str());
    EXPECT_EQ(3, texture->getFrameCount());
    EXPECT_EQ(1, texture->getOwnFrame());
    EXPECT_STREQ("SLADRIP2", texture->getFrameTexture(1).c_str());
    EXPECT_STREQ("WALL57_2", texture->getFrameName(0).c_str());
    EXPECT_STREQ("WALL57_4", texture->getFrameName(2).c_str());
    EXPECT_FALSE(texture->getFrame(2).isEmpty());
    delete texture;
}

TEST(DoomTextureLumpPersistenceTest, AStillFlatHasOnlyItself)
{
    // Arrange and action
    DoomTextureLump *texture = importTexture("FLOOR4_8");
    if (texture == nullptr)
    {
        GTEST_SKIP() << DoomTestWads::notFound("doom.wad").c_str();
    }

    // Assert
    EXPECT_FALSE(texture->isAnimated());
    EXPECT_EQ(1, texture->getFrameCount());
    EXPECT_STREQ("FLOOR4_8", texture->getFrameName(0).c_str());
    delete texture;
}

TEST(DoomTextureLumpPersistenceTest, APictureOfTheHudHasOnlyItselfAndItsOffsets)
{
    // Arrange and action: the face of the player with all the health, looking ahead
    DoomTextureLump *texture = importTexture("STFST01");
    if (texture == nullptr)
    {
        GTEST_SKIP() << DoomTestWads::notFound("doom.wad").c_str();
    }

    // Assert
    EXPECT_EQ(DoomTextureLump::HUD, texture->getKind());
    EXPECT_FALSE(texture->isAnimated());
    EXPECT_EQ(1, texture->getFrameCount());
    EXPECT_STREQ("STFST01", texture->getFrameName(0).c_str());
    EXPECT_EQ(24, texture->getWidth());
    EXPECT_EQ(29, texture->getHeight());
    EXPECT_EQ(-5, texture->getPicture().getLeftOffset());
    EXPECT_EQ(-2, texture->getPicture().getTopOffset());
    delete texture;
}

TEST(DoomTextureLumpPersistenceTest, ASpriteHasTheFramesOfItsSpriteSeenFromItsAngle)
{
    // Arrange and action
    DoomTextureLump *sprite = importTexture("TROOA2A8");
    DoomTextureLump *death = importTexture("TROOI0");
    if (sprite == nullptr || death == nullptr)
    {
        GTEST_SKIP() << DoomTestWads::notFound("doom.wad").c_str();
    }

    // Assert: the frames A to H from the angle 2 and I to U, of every angle; I0 is seen from the front
    EXPECT_EQ(DoomTextureLump::SPRITE, sprite->getKind());
    EXPECT_TRUE(sprite->isAnimated());
    EXPECT_STREQ("TROO", sprite->getAnimationName().c_str());
    EXPECT_EQ(2, sprite->getAngle());
    ASSERT_EQ(21, sprite->getFrameCount());
    EXPECT_EQ(0, sprite->getOwnFrame());
    EXPECT_STREQ("TROOB2B8", sprite->getFrameName(1).c_str());
    EXPECT_STREQ("TROOI0", sprite->getFrameName(8).c_str());
    EXPECT_STREQ("U", sprite->getFrameLetter(20).c_str());
    EXPECT_EQ(40, sprite->getWidth());
    EXPECT_EQ(55, sprite->getHeight());
    EXPECT_EQ(17, sprite->getPicture().getLeftOffset());
    EXPECT_EQ(50, sprite->getPicture().getTopOffset());
    EXPECT_EQ(1564, sprite->getByteSize());
    EXPECT_EQ(1, death->getAngle());
    EXPECT_EQ(8, death->getOwnFrame());
    EXPECT_STREQ("TROOA1", death->getFrameName(0).c_str());
    delete sprite;
    delete death;
}

TEST(DoomTextureLumpPersistenceTest, ASpriteFromTheSecondAngleOfANameHasItsPictureMirrored)
{
    // Arrange and action: SARGE8, whose frames A to D are the second pictures of SARGA2A8 to SARGD2D8
    DoomTextureLump *sprite = importTexture("SARGE8");
    DoomTextureLump *front = importTexture("SARGA2A8");
    if (sprite == nullptr || front == nullptr)
    {
        GTEST_SKIP() << DoomTestWads::notFound("doom.wad").c_str();
    }

    // Assert: the picture of 59 texels with its origin at 29 is mirrored with its origin at 59 - 29
    EXPECT_EQ(8, sprite->getAngle());
    ASSERT_EQ(14, sprite->getFrameCount());
    EXPECT_EQ(4, sprite->getOwnFrame());
    EXPECT_STREQ("SARGA2A8", sprite->getFrameName(0).c_str());
    EXPECT_STREQ("A", sprite->getFrameLetter(0).c_str());
    EXPECT_TRUE(sprite->isFrameMirrored(0));
    EXPECT_FALSE(sprite->isFrameMirrored(4));
    EXPECT_EQ(30, sprite->getFrame(0).getLeftOffset());
    const int y = front->getHeight() / 2;
    for (int x = 0; x < front->getWidth(); x++)
    {
        EXPECT_EQ(front->getPicture().isOpaque(x, y), sprite->getFrame(0).isOpaque(front->getWidth() - 1 - x, y));
    }
    delete sprite;
    delete front;
}

TEST(DoomTextureLumpPersistenceTest, ALumpThatIsNotATextureIsRefused)
{
    // Arrange
    if (!hasDoomWad())
    {
        GTEST_SKIP() << DoomTestWads::notFound("doom.wad").c_str();
    }

    // Action and assert
    bool refused = false;
    try
    {
        delete importTexture("PLAYPAL");
    }
    catch (const java::IOException &)
    {
        refused = true;
    }
    EXPECT_TRUE(refused);
}
