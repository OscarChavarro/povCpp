#ifndef __VSDK_VGA_FONT_PERSISTENCE__
#define __VSDK_VGA_FONT_PERSISTENCE__

class PersistenceElement;
class VgaFont;

/**
Reads the fonts of the text mode of the VGA in the raw format of its BIOS
(the files .F08, .F14, .F16 ...): the rows of the 256 glyphs, glyph
after glyph, one byte for each row, so that the height of the glyphs is the
length of the font over 256.

C++ port of Java's `vsdk.toolkit.io.image.VgaFontPersistence`.
*/
class VgaFontPersistence
{
  public:
    static constexpr int MAXIMUM_GLYPH_HEIGHT = 32;

  private:
    static constexpr const char *FONT_TYPE = "vsdk.toolkit.media.VgaFont";

    VgaFontPersistence();

  public:
    /**
    The font of the next length bytes, owned by the caller. Throws
    java::IOException when length is not that of a font of 1 to
    MAXIMUM_GLYPH_HEIGHT rows, or the font can not be read.
    */
    static VgaFont *importFont(PersistenceElement &in, int length);
};

#endif
