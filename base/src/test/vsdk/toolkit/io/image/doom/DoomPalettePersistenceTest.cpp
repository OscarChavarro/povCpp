#include <gtest/gtest.h>

#include "java/io/IOException.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/geometry/doom/wad/WadArchivePersistence.h"
#include "vsdk/toolkit/io/image/doom/DoomPalettePersistence.h"
#include "vsdk/toolkit/media/RGBColorPalette.h"
#include "vsdk/toolkit/io/geometry/doom/wad/DoomTestWads.h"

/**
The tests of DoomPalettePersistence, with their helpers.
*/
class DoomPalettePersistenceTest : public ::testing::Test
{
  protected:
    /**
    The color of the palette in bytes
    */
    static void expectColor(const RGBColorPalette &palette, int index, int red, int green, int blue);
};

void DoomPalettePersistenceTest::expectColor(const RGBColorPalette &palette, int index, int red, int green, int blue)
{
    const ColorRgb *color = palette.getColorAt(index);
    ASSERT_NE(nullptr, color);
    EXPECT_EQ(red, static_cast<int>(color->r() * 255.0 + 0.5)) << "color " << index;
    EXPECT_EQ(green, static_cast<int>(color->g() * 255.0 + 0.5)) << "color " << index;
    EXPECT_EQ(blue, static_cast<int>(color->b() * 255.0 + 0.5)) << "color " << index;
    delete color;
}

TEST_F(DoomPalettePersistenceTest, ReadsTheFirstPaletteOfPlaypal)
{
    // Arrange
    const java::String path = DoomTestWads::pathOf("doom.wad");
    FilePersistenceElement *in = FilePersistenceElement::open(path.c_str(), FilePersistenceElement::OPEN_READ);
    if (in == nullptr)
    {
        GTEST_SKIP() << DoomTestWads::notFound("doom.wad").c_str();
    }
    const WadDirectory directory = WadArchivePersistence::importDirectory(*in);
    const WadLump &playpal = directory.getLump(directory.findLump("PLAYPAL"));
    in->seek(playpal.getPosition());

    // Action
    RGBColorPalette *palette = DoomPalettePersistence::importPalette(*in, playpal.getSize());
    in->close();
    delete in;

    // Assert
    EXPECT_EQ(256, palette->size());
    expectColor(*palette, 0, 0, 0, 0);
    expectColor(*palette, 1, 31, 23, 11);
    expectColor(*palette, 4, 255, 255, 255);
    delete palette;
}

TEST_F(DoomPalettePersistenceTest, ALumpShorterThanAPaletteIsNotRead)
{
    // Arrange
    java::ArrayList<unsigned char> bytes;
    for (int i = 0; i < 100; i++)
    {
        bytes.add(0);
    }
    FilePersistenceElement *in = FilePersistenceElement::ofBytes(&bytes.get(0), static_cast<int>(bytes.size()));

    // Action
    java::String message;
    try
    {
        delete DoomPalettePersistence::importPalette(*in, static_cast<int>(bytes.size()));
    }
    catch (const java::IOException &e)
    {
        message = e.getMessage();
    }
    delete in;

    // Assert
    EXPECT_STREQ("DoomPalettePersistence: the lump is shorter than a palette", message.c_str());
}
