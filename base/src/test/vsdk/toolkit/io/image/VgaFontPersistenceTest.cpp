#include <gtest/gtest.h>

#include "java/io/IOException.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/image/VgaFontPersistence.h"
#include "vsdk/toolkit/media/VgaFont.h"

/*
C++ counterpart of Java's `VgaFontPersistenceTest`: the fonts of the VGA in
the raw format of its BIOS.
*/
namespace {

/// A font of 256 glyphs of height rows, all empty but the row y of 'A', with its left and right pixels
java::ArrayList<unsigned char> fontOf(int height, int y)
{
    java::ArrayList<unsigned char> rows;
    for ( int i = 0; i < VgaFont::GLYPHS * height; i++ ) {
        rows.add(0);
    }
    rows.set('A' * height + y, 0x81);
    return rows;
}

/// The font of the bytes, or nullptr when the reader throws java::IOException
VgaFont* read(const unsigned char* bytes, int length)
{
    FilePersistenceElement* in = FilePersistenceElement::ofBytes(bytes, length);
    VgaFont* font = nullptr;
    try {
        font = VgaFontPersistence::importFont(*in, length);
    }
    catch ( const java::IOException& ) {
        font = nullptr;
    }
    delete in;
    return font;
}

}

TEST(VgaFontPersistenceTest, given_fontOf16Rows_when_read_then_itsGlyphs)
{
    // Arrange
    java::ArrayList<unsigned char> rows = fontOf(16, 5);

    // Action
    VgaFont* font = read(&rows.get(0), static_cast<int>(rows.size()));

    // Assert
    ASSERT_NE(nullptr, font);
    EXPECT_EQ(16, font->getGlyphHeight());
    EXPECT_EQ(0x81, font->getRow('A', 5));
    EXPECT_TRUE(font->isSet('A', 0, 5));
    EXPECT_TRUE(font->isSet('A', 7, 5));
    EXPECT_FALSE(font->isSet('A', 1, 5));
    EXPECT_FALSE(font->isSet('A', 0, 4));
    EXPECT_FALSE(font->isSet('B', 0, 5));
    delete font;
}

TEST(VgaFontPersistenceTest, given_lengthThatIsNotAFont_when_read_then_fails)
{
    // Arrange
    java::ArrayList<unsigned char> rows;
    for ( int i = 0; i < VgaFont::GLYPHS * 16 + 1; i++ ) {
        rows.add(0);
    }
    const unsigned char empty[1] = {0};

    // Action and assert
    EXPECT_EQ(nullptr, read(&rows.get(0), static_cast<int>(rows.size())));
    EXPECT_EQ(nullptr, read(empty, 0));
}
