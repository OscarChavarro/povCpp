#include <gtest/gtest.h>
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/media/GrayScalePalette.h"

TEST(GrayScalePaletteTest, EveryLevelIsItsOwnNearestColor) {
    // 1. Arrange
    GrayScalePalette palette;
    int i;

    for ( i = 0; i < 256; i++ ) {
        ColorRgb *color = palette.getColorAt(i);

        // Action
        const int index = palette.selectNearestIndexToRgb(*color);

        // Assert
        EXPECT_EQ(index, i);
        delete color;
    }
}
