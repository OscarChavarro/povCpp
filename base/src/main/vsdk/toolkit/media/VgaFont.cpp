#include "java/lang/IllegalArgumentException.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/media/VgaFont.h"

constexpr int VgaFont::GLYPHS;
constexpr int VgaFont::GLYPH_WIDTH;

VgaFont::VgaFont(const java::ArrayList<unsigned char> &inRows, int inGlyphHeight)
    : rows(inRows), glyphHeight(inGlyphHeight)
{
    if (inGlyphHeight <= 0 || static_cast<long>(inRows.size()) != static_cast<long>(GLYPHS) * inGlyphHeight)
    {
        throw java::IllegalArgumentException(java::String("VgaFont: ") +
                                             java::String::valueOf(static_cast<long>(inRows.size())) +
                                             " bytes are not " + java::String::valueOf(static_cast<long>(GLYPHS)) +
                                             " glyphs of " + java::String::valueOf(static_cast<long>(inGlyphHeight)) +
                                             " rows");
    }
}

int VgaFont::getGlyphHeight() const
{
    return glyphHeight;
}

/**
The row y of the glyph of the character, from the top one: the bit 7 is
its left pixel
*/
int VgaFont::getRow(int character, int y) const
{
    return rows.get(character * glyphHeight + y);
}

/**
Tells whether the pixel of the column x and the row y of the glyph of the
character is drawn with the color of the character
*/
bool VgaFont::isSet(int character, int x, int y) const
{
    return (getRow(character, y) & (0x80 >> x)) != 0;
}
