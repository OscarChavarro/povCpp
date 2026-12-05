#include <vector>
#include <gtest/gtest.h>
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/media/RGBImageFloatUncompressed.h"
#include "vsdk/toolkit/media/RGBPixel.h"

TEST(RGBImageFloatUncompressedTest, KeepsUnboundedComponentsAndClampsRgbPixels) {
    // 1. Arrange
    RGBImageFloatUncompressed image;
    RGBPixel pixel;

    // Action
    const bool initialized = image.init(2, 1);

    // Assert
    ASSERT_TRUE(initialized);
    EXPECT_EQ(0.0, image.getPixel(1, 0).getG());

    // Action
    image.putPixel(0, 0, 1500.25, -3.0, 0.5);
    const ColorRgb color = image.getPixel(0, 0);
    image.getPixelRgb(0, 0, &pixel);

    // Assert
    EXPECT_EQ(1500.25, color.getR());
    EXPECT_EQ(-3.0, color.getG());
    EXPECT_EQ(0.5, color.getB());
    EXPECT_EQ(255, (unsigned char)pixel.r);
    EXPECT_EQ(0, (unsigned char)pixel.g);
    EXPECT_EQ(127, (unsigned char)pixel.b);

    // Action
    pixel.r = (char)255;
    pixel.g = 0;
    pixel.b = (char)51;
    image.putPixelRgb(1, 0, &pixel);

    // Assert
    EXPECT_EQ(1.0, image.getPixel(1, 0).getR());
    EXPECT_DOUBLE_EQ(0.2, image.getPixel(1, 0).getB());
}
