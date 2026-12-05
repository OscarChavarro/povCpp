#include <gtest/gtest.h>
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/media/RGBColorPalette.h"

TEST(RGBColorPaletteTest, GrayLevelsAreExact) {
    // 1. Arrange
    const RGBColorPalette palette;
    int i;

    for ( i = 0; i < 256; i++ ) {
        // Action
        ColorRgb *color = palette.getColorAt(i);

        // Assert
        EXPECT_EQ(color->r(), i / 255.0);
        EXPECT_EQ(color->g(), i / 255.0);
        EXPECT_EQ(color->b(), i / 255.0);
        delete color;
    }
}

TEST(RGBColorPaletteTest, SingleColorIsTheSameForEveryParameter) {
    // 1. Arrange
    RGBColorPalette palette;
    palette.init(1);
    palette.setColorAt(0, 0.25, 0.5, 0.75);

    // Action
    ColorRgb *first = palette.evalLinear(0.0);
    ColorRgb *last = palette.evalLinear(1.0);

    // Assert
    EXPECT_EQ(first->r(), 0.25);
    EXPECT_EQ(first->g(), 0.5);
    EXPECT_EQ(first->b(), 0.75);
    EXPECT_EQ(last->r(), 0.25);
    EXPECT_EQ(last->g(), 0.5);
    EXPECT_EQ(last->b(), 0.75);
    delete first;
    delete last;
}

TEST(RGBColorPaletteTest, SingleGrayLevelIsBlack) {
    // 1. Arrange
    RGBColorPalette palette;

    // Action
    palette.init(1);

    // Assert
    ColorRgb *color = palette.getColorAt(0);
    EXPECT_EQ(color->r(), 0.0);
    delete color;
}
