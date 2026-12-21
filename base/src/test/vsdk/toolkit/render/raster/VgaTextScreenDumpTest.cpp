#include <gtest/gtest.h>

#include "java/lang/IllegalArgumentException.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/media/RGBImageUncompressed.h"
#include "vsdk/toolkit/media/RGBPixel.h"
#include "vsdk/toolkit/media/VgaFont.h"
#include "vsdk/toolkit/render/raster/VgaTextScreenDump.h"

/*
C++ counterpart of Java's `VgaTextScreenDumpTest`: the image of a screen of
text of the VGA, with a font of 2 rows in which the glyph of 'A' has only its
left pixel in its second row: the screen is all spaces, gray on black, but a
blinking 'A' yellow on blue in the column 79 of the row 24.
*/
namespace {

VgaFont createFont()
{
    java::ArrayList<unsigned char> rows;
    for ( int i = 0; i < VgaFont::GLYPHS * 2; i++ ) {
        rows.add(0);
    }
    rows.set('A' * 2 + 1, 0x80);
    return VgaFont(rows, 2);
}

java::ArrayList<unsigned char> bytesOf(int size)
{
    java::ArrayList<unsigned char> bytes;
    for ( int i = 0; i < size; i += 2 ) {
        bytes.add(' ');
        if ( i + 1 < size ) {
            bytes.add(0x07);
        }
    }
    return bytes;
}

VgaTextScreenDump createDump()
{
    java::ArrayList<unsigned char> bytes = bytesOf(VgaTextScreenDump::SIZE);
    const int cell = 2 * (24 * VgaTextScreenDump::COLUMNS + 79);
    bytes.set(cell, 'A');
    bytes.set(cell + 1, 0x9E);
    return VgaTextScreenDump(bytes);
}

int rgbAt(const RGBImageUncompressed& image, int x, int y)
{
    RGBPixel* p = image.getPixel(x, y);
    const int rgb = ((p->r & 0xFF) << 16) | ((p->g & 0xFF) << 8) | (p->b & 0xFF);
    delete p;
    return rgb;
}

}

TEST(VgaTextScreenDumpTest, given_dump_when_cellsRead_then_theirCharactersAndColors)
{
    // Arrange
    VgaTextScreenDump dump = createDump();

    // Action and assert
    EXPECT_EQ('A', dump.getCharacter(79, 24));
    EXPECT_EQ(0x0E, dump.getForeground(79, 24));
    EXPECT_EQ(1, dump.getBackground(79, 24));
    EXPECT_TRUE(dump.isBlinking(79, 24));
    EXPECT_EQ(' ', dump.getCharacter(0, 0));
    EXPECT_FALSE(dump.isBlinking(0, 0));
    EXPECT_THROW(static_cast<void>(VgaTextScreenDump(bytesOf(3999))), java::IllegalArgumentException);
}

TEST(VgaTextScreenDumpTest, given_dumpAndFont_when_imageComputed_then_glyphsInTheirColors)
{
    // Arrange
    VgaTextScreenDump dump = createDump();
    VgaFont font = createFont();

    // Action
    RGBImageUncompressed* shown = dump.computeImage(font, true);
    RGBImageUncompressed* hidden = dump.computeImage(font, false);

    // Assert
    EXPECT_EQ(640, shown->getXSize());
    EXPECT_EQ(50, shown->getYSize());
    EXPECT_EQ(0xFFFF55, rgbAt(*shown, 632, 49));
    EXPECT_EQ(0x0000AA, rgbAt(*shown, 632, 48));
    EXPECT_EQ(0x0000AA, rgbAt(*shown, 633, 49));
    EXPECT_EQ(0x000000, rgbAt(*shown, 0, 0));
    EXPECT_EQ(0x0000AA, rgbAt(*hidden, 632, 49));
    delete shown;
    delete hidden;
}

TEST(VgaTextScreenDumpTest, given_viewport_when_scaled_then_largestWholeFactorCentered)
{
    // Action and assert
    EXPECT_EQ(2, VgaTextScreenDump::getScale(640, 400, 1920, 1080));
    EXPECT_EQ(4, VgaTextScreenDump::getScale(640, 400, 2560, 1600));
    EXPECT_EQ(1, VgaTextScreenDump::getScale(640, 400, 500, 300));
    EXPECT_EQ(320, VgaTextScreenDump::getOffset(640, 2, 1920));
    EXPECT_EQ(140, VgaTextScreenDump::getOffset(400, 2, 1080));
    EXPECT_EQ(-70, VgaTextScreenDump::getOffset(640, 1, 500));
}
