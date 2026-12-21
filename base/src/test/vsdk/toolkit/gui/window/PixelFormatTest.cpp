#include <gtest/gtest.h>

#include "vsdk/toolkit/gui/window/PixelFormat.h"

TEST(PixelFormatTest, given_theMasks_when_mappingAColor_then_eachChannelGoesToItsBits)
{
    const PixelFormat rgb888(4, false, 0xFF0000U, 0x00FF00U, 0x0000FFU);
    EXPECT_TRUE(rgb888.isRgb888());
    EXPECT_EQ(0x123456U, rgb888.mapColor(0x123456U));
    const PixelFormat rgb565(2, false, 0xF800U, 0x07E0U, 0x001FU);
    EXPECT_FALSE(rgb565.isRgb888());
    EXPECT_EQ(0xF800U, rgb565.mapColor(0xFF0000U));
    EXPECT_EQ(0x07E0U, rgb565.mapColor(0x00FF00U));
    const PixelFormat rgb101010(4, false, 0x3FF00000U, 0x000FFC00U, 0x000003FFU);
    EXPECT_EQ(0x3FFFFFFFU, rgb101010.mapColor(0xFFFFFFU));
}

TEST(PixelFormatTest, given_theOtherByteOrder_when_mappingAColor_then_itsBytesAreSwapped)
{
    EXPECT_EQ(0x56341200U, PixelFormat(4, true, 0xFF0000U, 0x00FF00U, 0x0000FFU).mapColor(0x123456U));
    EXPECT_EQ(0x00F8U, PixelFormat(2, true, 0xF800U, 0x07E0U, 0x001FU).mapColor(0xFF0000U));
    EXPECT_TRUE(PixelFormat().isEmpty());
}
