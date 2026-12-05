#include <gtest/gtest.h>
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/media/RGBImageUncompressed.h"

// Black and red on the top row, green and white on the bottom one
static void buildImage(RGBImageUncompressed *image) {
    const char full = (char)255;

    image->init(2, 2);
    image->putPixel(1, 0, full, 0, 0);
    image->putPixel(0, 1, 0, full, 0);
    image->putPixel(1, 1, full, full, full);
}

static void expectColor(ColorRgb *color, double r, double g, double b) {
    EXPECT_NEAR(color->r(), r, 1.0e-12);
    EXPECT_NEAR(color->g(), g, 1.0e-12);
    EXPECT_NEAR(color->b(), b, 1.0e-12);
    delete color;
}

// Each pixel covers the same part of [0, 1)
TEST(ImageTest, NearestColorReachesEveryPixel) {
    // 1. Arrange
    RGBImageUncompressed image;
    buildImage(&image);

    // Action / Assert
    expectColor(image.getColorRgbNearest(0.49, 0.49), 0, 0, 0);
    expectColor(image.getColorRgbNearest(0.51, 0.0), 1, 0, 0);
    expectColor(image.getColorRgbNearest(0.9, 0.49), 1, 0, 0);
    expectColor(image.getColorRgbNearest(0.0, 0.9), 0, 1, 0);
    expectColor(image.getColorRgbNearest(0.99, 0.99), 1, 1, 1);
    expectColor(image.getColorRgbNearest(-0.1, 0.2), 1, 0, 0);
    expectColor(image.getColorRgbNearest(-1.0e-18, -1.0e-18), 1, 1, 1);
}

// The fractional part of -1e-18 is rounded to 1, the place of the first pixel
TEST(ImageTest, BiLinearColorAtATinyNegativePositionIsTheFirstPixel) {
    // 1. Arrange
    RGBImageUncompressed image;
    buildImage(&image);
    image.putPixel(0, 0, (char)255, (char)51, 0);

    // Action / Assert
    expectColor(image.getColorRgbBiLinear(-1.0e-18, -1.0e-18), 1.0, 0.2, 0.0);
}
