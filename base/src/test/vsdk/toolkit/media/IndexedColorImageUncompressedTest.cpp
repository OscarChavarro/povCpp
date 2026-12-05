#include <gtest/gtest.h>
#include "vsdk/toolkit/media/IndexedColorImageUncompressed.h"
#include "vsdk/toolkit/media/RGBColorPalette.h"
#include "vsdk/toolkit/media/RGBPixel.h"

static void expectPixel(const Image &image, int x, int y, int r, int g, int b) {
    RGBPixel pixel;

    image.getPixelRgb(x, y, &pixel);
    EXPECT_EQ((int)(unsigned char)pixel.r, r);
    EXPECT_EQ((int)(unsigned char)pixel.g, g);
    EXPECT_EQ((int)(unsigned char)pixel.b, b);
}

TEST(IndexedColorImageUncompressedTest, IndexSelectsTheColorOfASmallPalette) {
    // 1. Arrange
    // The image deletes its palette
    RGBColorPalette *palette = new RGBColorPalette();
    palette->init(3);
    palette->setColorAt(0, 1, 0, 0);
    palette->setColorAt(1, 0, 1, 0);
    palette->setColorAt(2, 0, 0, 1);
    IndexedColorImageUncompressed image(palette);
    image.init(4, 1);
    int i;

    // Action
    for ( i = 0; i < 3; i++ ) {
        image.putPixel(i, 0, (char)i);
    }
    image.putPixel(3, 0, (char)200);

    // Assert
    expectPixel(image, 0, 0, 255, 0, 0);
    expectPixel(image, 1, 0, 0, 255, 0);
    expectPixel(image, 2, 0, 0, 0, 255);
    // There is no color 200: the last one is used
    expectPixel(image, 3, 0, 0, 0, 255);
}

TEST(IndexedColorImageUncompressedTest, GrayLevelsAreReadExactly) {
    // 1. Arrange
    IndexedColorImageUncompressed image;
    image.init(1, 1);
    int i;

    for ( i = 0; i < 256; i++ ) {
        // Action
        image.putPixel(0, 0, (char)i);

        // Assert
        expectPixel(image, 0, 0, i, i, i);
    }
}
