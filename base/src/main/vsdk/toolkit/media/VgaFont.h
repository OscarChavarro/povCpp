#ifndef __VSDK_VGA_FONT__
#define __VSDK_VGA_FONT__

#include "java/util/ArrayList.txx"

/**
A font of the text mode of the VGA, as its BIOS keeps it: one glyph
for each of the 256 characters of the code page of the screen, each one
GLYPH_WIDTH pixels wide and of the same height, one byte for each row of a
glyph, its left pixel in the high bit.

C++ port of Java's `vsdk.toolkit.media.VgaFont`.
*/
class VgaFont
{
  public:
    static constexpr int GLYPHS = 256;
    static constexpr int GLYPH_WIDTH = 8;

  private:
    java::ArrayList<unsigned char> rows;
    int glyphHeight;

  public:
    /**
    rows has the glyphHeight rows of each of the GLYPHS glyphs, from the top
    one, glyph after glyph. Throws java::IllegalArgumentException when it has
    not that many rows.
    */
    VgaFont(const java::ArrayList<unsigned char> &inRows, int inGlyphHeight);

    int getGlyphHeight() const;
    int getRow(int character, int y) const;
    bool isSet(int character, int x, int y) const;
};

#endif
