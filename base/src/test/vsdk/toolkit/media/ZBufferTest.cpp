#include <gtest/gtest.h>
#include "vsdk/toolkit/media/RGBAImageUncompressed.h"
#include "vsdk/toolkit/media/RGBColorPalette.h"
#include "vsdk/toolkit/media/RGBImageUncompressed.h"
#include "vsdk/toolkit/media/RGBPixel.h"
#include "vsdk/toolkit/media/ZBuffer.h"

static void expectPixel(const Image &image, int x, int y, int r, int g, int b) {
    RGBPixel pixel;

    image.getPixelRgb(x, y, &pixel);
    EXPECT_EQ((int)(unsigned char)pixel.r, r);
    EXPECT_EQ((int)(unsigned char)pixel.g, g);
    EXPECT_EQ((int)(unsigned char)pixel.b, b);
}

TEST(ZBufferTest, FullIntensityDoesNotOverflowToBlack) {
    // 1. Arrange
    ZBuffer buffer(3, 1);
    buffer.setDepth(0, 0, 0.0f);
    buffer.setDepth(1, 0, 1.0f);
    buffer.setDepth(2, 0, 1.5f);
    // From black at depth 0 to white at depth 1
    RGBColorPalette palette;
    palette.init(2);

    // Action
    RGBImageUncompressed *opaque = buffer.exportRGBImage(&palette);
    RGBAImageUncompressed *withAlpha = buffer.exportRGBAImage(&palette);

    // Assert
    expectPixel(*opaque, 0, 0, 0, 0, 0);
    expectPixel(*opaque, 1, 0, 255, 255, 255);
    expectPixel(*opaque, 2, 0, 255, 255, 255);
    expectPixel(*withAlpha, 1, 0, 255, 255, 255);
    delete opaque;
    delete withAlpha;
}
