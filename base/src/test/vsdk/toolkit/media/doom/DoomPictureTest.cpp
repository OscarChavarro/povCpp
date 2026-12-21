#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/media/RGBAImageUncompressed.h"
#include "vsdk/toolkit/media/RGBAPixel.h"
#include "vsdk/toolkit/media/RGBColorPalette.h"
#include "vsdk/toolkit/media/RGBImageUncompressed.h"
#include "vsdk/toolkit/media/RGBPixel.h"
#include "vsdk/toolkit/media/doom/DoomPicture.h"

/**
The tests of DoomPicture, with their helpers.
*/
class DoomPictureTest : public ::testing::Test
{
  protected:
    static java::ArrayList<unsigned char> bytesOf(const int *values, int count);
};

java::ArrayList<unsigned char> DoomPictureTest::bytesOf(const int *values, int count)
{
    java::ArrayList<unsigned char> bytes;
    for (int i = 0; i < count; i++)
    {
        bytes.add(static_cast<unsigned char>(values[i]));
    }
    return bytes;
}

TEST_F(DoomPictureTest, IsEmptyWithoutTexels)
{
    // Arrange
    const DoomPicture empty;

    // Action and assert
    EXPECT_TRUE(empty.isEmpty());
    EXPECT_FALSE(empty.hasTransparency());
    EXPECT_EQ(0, empty.getWidth());
}

TEST_F(DoomPictureTest, ExportsTheColorsOfItsTexelsAndBlackForTheTransparentOnes)
{
    // Arrange: two texels of the color 1 and a transparent one, with a palette whose color 1 is (255, 128, 0)
    const int indexes[] = { 1, 7, 1 };
    const int opaque[] = { 1, 0, 1 };
    const DoomPicture picture(3, 1, 0, 0, bytesOf(indexes, 3), bytesOf(opaque, 3));
    RGBColorPalette palette;
    palette.setColorAt(1, 1.0, 128 / 255.0, 0.0);
    palette.setColorAt(7, 1.0, 1.0, 1.0);

    // Action
    RGBImageUncompressed *image = picture.exportToRgbImage(palette);

    // Assert
    RGBPixel texel;
    image->getPixelRgb(0, 0, &texel);
    EXPECT_EQ(255, static_cast<unsigned char>(texel.r));
    EXPECT_EQ(128, static_cast<unsigned char>(texel.g));
    EXPECT_EQ(0, static_cast<unsigned char>(texel.b));
    image->getPixelRgb(1, 0, &texel);
    EXPECT_EQ(0, static_cast<unsigned char>(texel.r));
    EXPECT_EQ(0, static_cast<unsigned char>(texel.g));
    EXPECT_TRUE(picture.hasTransparency());
    delete image;
}

TEST_F(DoomPictureTest, ExportsItsTransparentTexelsWithoutAlpha)
{
    // Arrange: a texel of the color 1 and a transparent one
    const int indexes[] = { 1, 7 };
    const int opaque[] = { 1, 0 };
    const DoomPicture picture(2, 1, 0, 0, bytesOf(indexes, 2), bytesOf(opaque, 2));
    RGBColorPalette palette;
    palette.setColorAt(1, 1.0, 128 / 255.0, 0.0);
    palette.setColorAt(7, 1.0, 1.0, 1.0);

    // Action
    RGBAImageUncompressed *image = picture.exportToRgbaImage(palette);

    // Assert
    RGBAPixel texel;
    image->getPixelRgba(0, 0, &texel);
    EXPECT_EQ(255, static_cast<unsigned char>(texel.r));
    EXPECT_EQ(128, static_cast<unsigned char>(texel.g));
    EXPECT_EQ(255, static_cast<unsigned char>(texel.a));
    image->getPixelRgba(1, 0, &texel);
    EXPECT_EQ(0, static_cast<unsigned char>(texel.a));
    delete image;
}
