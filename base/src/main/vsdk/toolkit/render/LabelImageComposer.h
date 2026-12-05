#ifndef __LABEL_IMAGE_COMPOSER__
#define __LABEL_IMAGE_COMPOSER__

#include "java/util/ArrayList.h"

class ColorRgb;
class RGBAImageUncompressed;

/**
Toolkit independent steps of the rasterization of a text label, shared by
the adapters that draw the glyphs themselves (i.e. `GlfwSystem` with
FreeType): the code points of the text, the size of the label (the text
and `MARGIN` pixels around it), the accumulated coverage of the glyphs, and
the final image of the text color with the coverage as alpha (bottom row
first, as OpenGL expects). It also gives the passes of a bordered label (the
text drawn at `BORDER_PASS_OFFSETS` in the background color, then at
`BORDER_FOREGROUND_OFFSET` in the text color, over a label
`BORDER_GROWTH` pixels larger).

C++ counterpart of Java's `vsdk.toolkit.render.LabelImageComposer`. C++
port notes: the text is a byte array with its length (it still ends at its
first zero byte), the coverage of the label is an int array of width x
height values, the glyph is a byte array (FreeType's bitmap, values 0 to
255), and the composed image is new, owned by the caller.
*/
class LabelImageComposer {
public:
    /// Pixels around the text of a rasterized label
    static constexpr int MARGIN = 2;
    /// Offsets (x, y) of the background passes of a bordered label
    static const int BORDER_PASS_OFFSETS[4][2];
    /// Offset (x, y) of the foreground pass of a bordered label
    static const int BORDER_FOREGROUND_OFFSET[2];
    /// Extra width and height of a bordered label
    static constexpr int BORDER_GROWTH = 2;

    /**
    @param bytes UTF-8 text (it ends at its first zero byte, if any)
    @param length number of bytes of the text
    @return its code points; a lead byte takes the continuation bytes that
    follow it, up to the ones it announces (malformed sequences are not
    rejected)
    */
    static java::ArrayList<long> decodeUtf8(const char* bytes, long length);

    /**
    @param textWidth sum of the advances of the glyphs, in pixels
    @return width of the label: the text and the margins, at least 1
    */
    static int calculateLabelWidth(int textWidth);

    /**
    @param ascender pixels above the baseline
    @param descender pixels below the baseline
    @return height of the label: the line and the margins, at least 1
    */
    static int calculateLabelHeight(int ascender, int descender);

    /**
    Accumulates the coverage of a glyph: each covered pixel keeps the maximum
    of its coverage and the glyph's; the pixels out of the label are skipped.
    @param coverage coverage of the label (0 to 255), row by row from the top
    @param width width of the label
    @param height height of the label
    @param glyph coverage of the glyph (0 to 255), `pitch` values per row
    @param glyphWidth columns of the glyph
    @param glyphRows rows of the glyph
    @param pitch values per row of the glyph
    @param x0 column of the label where the glyph starts (pen position plus
    the left bearing of the glyph)
    @param y0 row of the label where the glyph starts (baseline minus the top
    bearing of the glyph)
    */
    static void addGlyphCoverage(int* coverage, int width, int height,
                                 const unsigned char* glyph, int glyphWidth,
                                 int glyphRows, int pitch, int x0, int y0);

    /**
    @param coverage coverage of the label (0 to 255), row by row from the top
    @param width width of the label
    @param height height of the label
    @param color color of the text
    @return a new image (owned by the caller) of the color (each channel
    truncated from c * 255), with the coverage as alpha, whose first row is
    the bottom row of the label
    */
    static RGBAImageUncompressed* composeCoverageImage(const int* coverage,
                                                       int width, int height,
                                                       const ColorRgb& color);

private:
    LabelImageComposer();
};

#endif
