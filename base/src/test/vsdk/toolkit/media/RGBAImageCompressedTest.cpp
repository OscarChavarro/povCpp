#include <cstring>
#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/media/RGBAImageCompressed.h"

/*
C++ counterpart of the decompression tests of Java's
`RGBAImageCompressedTest`. Java's null result is an empty list.
*/
namespace {

const char BLOCK[8] = { 1, 2, 3, 4, 5, 6, 7, 8 };

void dxt1Block(int c0, int c1, int firstRow, int secondRow, char out[8])
{
    out[0] = (char)(c0 & 0xFF);
    out[1] = (char)(c0 >> 8);
    out[2] = (char)(c1 & 0xFF);
    out[3] = (char)(c1 >> 8);
    out[4] = (char)firstRow;
    out[5] = (char)secondRow;
    out[6] = 0;
    out[7] = 0;
}

void expectPixel(const java::ArrayList<unsigned char>& rgba, int i, int r,
                 int g, int b, int a)
{
    EXPECT_EQ(rgba.get(4 * i), r) << "pixel " << i;
    EXPECT_EQ(rgba.get(4 * i + 1), g) << "pixel " << i;
    EXPECT_EQ(rgba.get(4 * i + 2), b) << "pixel " << i;
    EXPECT_EQ(rgba.get(4 * i + 3), a) << "pixel " << i;
}

}

TEST(RGBAImageCompressedTest, given_opaqueDxt1Block_when_decompressed_then_fourColorsInterpolatedInThirds)
{
    // 1. Arrange
    RGBAImageCompressed image;
    char block[8];
    // Indexes of the first four pixels: 0, 1, 2, 3
    dxt1Block(0xF800, 0x001F, 0xE4, 0, block);
    image.initCompressed(4, 4, RGBAImageCompressed::COMPRESSION_DXT1, block,
        8);

    // Action
    java::ArrayList<unsigned char> rgba = image.decompressToRgba();

    // Assert
    ASSERT_EQ(rgba.size(), 4 * 4 * 4);
    expectPixel(rgba, 0, 255, 0, 0, 255);
    expectPixel(rgba, 1, 0, 0, 255, 255);
    expectPixel(rgba, 2, 170, 0, 85, 255);
    expectPixel(rgba, 3, 85, 0, 170, 255);
    expectPixel(rgba, 15, 255, 0, 0, 255);
}

TEST(RGBAImageCompressedTest, given_dxt1BlockWithTransparency_when_decompressed_then_halfwayAndTransparentBlack)
{
    // 1. Arrange
    RGBAImageCompressed image;
    char block[8];
    dxt1Block(0x001F, 0xF800, 0x04, 0x0E, block);
    image.initCompressed(2, 2, RGBAImageCompressed::COMPRESSION_DXT1, block,
        8);

    // Action
    java::ArrayList<unsigned char> rgba = image.decompressToRgba();

    // Assert
    // A 2 x 2 image takes the upper left pixels of the block
    ASSERT_EQ(rgba.size(), 2 * 2 * 4);
    expectPixel(rgba, 0, 0, 0, 255, 255);
    expectPixel(rgba, 1, 255, 0, 0, 255);
    expectPixel(rgba, 2, 127, 0, 127, 255);
    expectPixel(rgba, 3, 0, 0, 0, 0);
}

TEST(RGBAImageCompressedTest, given_dxt3Block_when_decompressed_then_explicitFourBitAlpha)
{
    // 1. Arrange
    char block[16] = { 0 };
    block[0] = 0x0F;
    dxt1Block(0xF800, 0x001F, 0, 0, block + 8);
    RGBAImageCompressed image;
    image.initCompressed(4, 4, RGBAImageCompressed::COMPRESSION_DXT3, block,
        16);

    // Action
    java::ArrayList<unsigned char> rgba = image.decompressToRgba();

    // Assert
    ASSERT_EQ(rgba.size(), 4 * 4 * 4);
    expectPixel(rgba, 0, 255, 0, 0, 255);
    expectPixel(rgba, 1, 255, 0, 0, 0);
}

TEST(RGBAImageCompressedTest, given_dxt5Block_when_decompressed_then_interpolatedAlpha)
{
    // 1. Arrange
    char block[16] = { 0 };
    block[0] = (char)200;
    block[1] = 100;
    // Alpha indexes of the first two pixels: 1, 2
    block[2] = 0x11;
    dxt1Block(0xF800, 0x001F, 0, 0, block + 8);
    RGBAImageCompressed image;
    image.initCompressed(4, 4, RGBAImageCompressed::COMPRESSION_DXT5, block,
        16);

    // Action
    java::ArrayList<unsigned char> rgba = image.decompressToRgba();

    // Assert
    ASSERT_EQ(rgba.size(), 4 * 4 * 4);
    EXPECT_EQ(rgba.get(0 * 4 + 3), 100);
    EXPECT_EQ(rgba.get(1 * 4 + 3), (6 * 200 + 100) / 7);
    EXPECT_EQ(rgba.get(2 * 4 + 3), 200);
}

TEST(RGBAImageCompressedTest, given_unknownFormat_when_decompressed_then_isNull)
{
    // 1. Arrange
    RGBAImageCompressed image;
    char block[8];
    std::memcpy(block, BLOCK, 8);
    image.initCompressed(4, 4, RGBAImageCompressed::COMPRESSION_UNKNOWN,
        block, 8);

    // Action
    java::ArrayList<unsigned char> rgba = image.decompressToRgba();

    // Assert
    EXPECT_EQ(rgba.size(), 0);
}
