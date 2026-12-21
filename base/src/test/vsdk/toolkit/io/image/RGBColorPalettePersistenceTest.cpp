#include <cmath>
#include <cstring>
#include <string>

#include <gtest/gtest.h>
#include "java/io/ByteArrayInputStream.h"
#include "java/io/InputStreamReader.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/io/image/RGBColorPalettePersistence.h"
#include "vsdk/toolkit/media/RGBColorPalette.h"

// Palettes read from GIMP texts and from raw bytes, with components from 0 to 1.

namespace {

// The colors as "r g b" lines, with the components scaled to bytes, and the
// palette deleted
std::string described(RGBColorPalette *palette) {
    std::string text;
    for ( int i = 0; i < palette->size(); i++ ) {
        const ColorRgb *color = palette->getColorAt(i);
        text += std::to_string(std::lround(color->getR() * 255)) + " " +
            std::to_string(std::lround(color->getG() * 255)) + " " +
            std::to_string(std::lround(color->getB() * 255)) + "\n";
        delete color;
    }
    delete palette;
    return text;
}

RGBColorPalette *gimpPalette(const char *text) {
    java::ByteArrayInputStream bytes(reinterpret_cast<const unsigned char *>(text),
        static_cast<int>(std::strlen(text)));
    java::InputStreamReader reader(bytes);
    return RGBColorPalettePersistence::importGimpPalette(reader);
}

// A stream that tells whether it was closed
class ClosingStream : public java::ByteArrayInputStream {
  public:
    bool closed = false;

    ClosingStream(const unsigned char *buffer, int length)
        : java::ByteArrayInputStream(buffer, length) {}

    void close() override { closed = true; }
};

} // namespace

TEST(RGBColorPalettePersistenceTest, given_gimpPalette_when_importing_then_readsTheLinesThatStartWithThreeNumbers)
{
    // 1. Arrange
    const char *text = "GIMP Palette\n"
        "Name: Test 2\n"
        "Columns: 3\n"
        "# 1 2 3\n"
        "255 0 0\tRed\n"
        "  0,128 , 255 Sky 2\n"
        "51 102 153 204\n"
        "12 34\n";

    // Action
    RGBColorPalette *palette = gimpPalette(text);
    const ColorRgb *color = palette->getColorAt(2);
    const double red = color->getR();
    delete color;

    // Assert
    EXPECT_EQ("255 0 0\n0 128 255\n51 102 153\n", described(palette));
    EXPECT_DOUBLE_EQ(0.2, red);
}

TEST(RGBColorPalettePersistenceTest, given_readerThatFails_when_importingAGimpPalette_then_keepsTheColorsRead)
{
    // Action
    // Java throws IOException; here a reading error ends the stream
    RGBColorPalette *palette = gimpPalette("10 20 30\n40 50");

    // Assert
    EXPECT_EQ("10 20 30\n", described(palette));
}

TEST(RGBColorPalettePersistenceTest, given_rawBytes_when_importing_then_readsAColorByTrioAndClosesTheStream)
{
    // 1. Arrange
    const unsigned char bytes[] = {255, 0, 51, 0, 128, 255, 7, 8};
    ClosingStream source(bytes, 8);

    // Action
    RGBColorPalette *palette = RGBColorPalettePersistence::importRawPalette(source);
    const ColorRgb *color = palette->getColorAt(0);
    const double red = color->getR();
    delete color;

    // Assert
    EXPECT_EQ("255 0 51\n0 128 255\n", described(palette));
    EXPECT_EQ(1.0, red);
    EXPECT_TRUE(source.closed);
}
