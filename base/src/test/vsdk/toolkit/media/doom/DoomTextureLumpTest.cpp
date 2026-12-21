#include <gtest/gtest.h>

#include "vsdk/toolkit/media/doom/DoomTextureLumpTestTextures.h"
#include "vsdk/toolkit/media/doom/DoomTextureLump.h"

/*
C++ counterpart of Java's `DoomTextureLumpTest`.
*/

TEST(DoomTextureLumpTest, AnAnimatedFlatStartsAtItsOwnFrame)
{
    // Arrange
    const DoomTextureLump texture = DoomTextureLumpTestTextures::animatedFlat();

    // Action and assert: a frame each 8 tics, from NUKAGE2, and back to NUKAGE1 after NUKAGE3
    EXPECT_TRUE(texture.isAnimated());
    EXPECT_STREQ("FLAT", texture.getKindName().c_str());
    EXPECT_EQ(3, texture.getFrameCount());
    EXPECT_EQ(1, texture.getFrameAt(0));
    EXPECT_EQ(1, texture.getFrameAt(7));
    EXPECT_EQ(2, texture.getFrameAt(8));
    EXPECT_EQ(0, texture.getFrameAt(16));
    EXPECT_EQ(1, texture.getFrameAt(24));
    EXPECT_STREQ("NUKAGE3", texture.getFrameName(2).c_str());
    EXPECT_STREQ("", texture.getFrameTexture(2).c_str());
    EXPECT_EQ(4, texture.getWidth());
}

TEST(DoomTextureLumpTest, ATextureWithoutAnimationAlwaysShowsItself)
{
    // Arrange
    const DoomTextureLump texture = DoomTextureLumpTestTextures::stillWallPatch(64, 128);

    // Action and assert
    EXPECT_FALSE(texture.isAnimated());
    EXPECT_STREQ("WALL PATCH", texture.getKindName().c_str());
    EXPECT_EQ(0, texture.getFrameAt(1000));
    EXPECT_EQ(64, texture.getWidth());
    EXPECT_EQ(128, texture.getHeight());
    EXPECT_EQ(4360, texture.getByteSize());
}

TEST(DoomTextureLumpTest, AnAnimatedPatchKnowsTheWallTextureOfEachFrame)
{
    // Arrange
    const DoomTextureLump texture = DoomTextureLumpTestTextures::animatedWallPatch();

    // Action and assert
    EXPECT_TRUE(texture.isAnimated());
    EXPECT_STREQ("SLADRIP2", texture.getFrameTexture(texture.getOwnFrame()).c_str());
    EXPECT_STREQ("WALL57_4", texture.getFrameName(2).c_str());
}

TEST(DoomTextureLumpTest, ASpriteKnowsItsAngleAndTheLetterAndTheMirrorOfEachFrame)
{
    // Arrange
    const DoomTextureLump sprite = DoomTextureLumpTestTextures::animatedSprite();
    const DoomTextureLump flat = DoomTextureLumpTestTextures::animatedFlat();

    // Action and assert
    EXPECT_STREQ("SPRITE", sprite.getKindName().c_str());
    EXPECT_TRUE(sprite.isAnimated());
    EXPECT_EQ(8, sprite.getAngle());
    EXPECT_TRUE(sprite.isFrameMirrored(0));
    EXPECT_FALSE(sprite.isFrameMirrored(1));
    EXPECT_STREQ("A", sprite.getFrameLetter(0).c_str());
    EXPECT_STREQ("E", sprite.getFrameLetter(1).c_str());
    EXPECT_EQ(0, flat.getAngle());
    EXPECT_STREQ("", flat.getFrameLetter(0).c_str());
    EXPECT_FALSE(flat.isFrameMirrored(0));
}
