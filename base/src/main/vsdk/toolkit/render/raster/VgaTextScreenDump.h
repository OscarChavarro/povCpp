#ifndef __VSDK_VGA_TEXT_SCREEN_DUMP__
#define __VSDK_VGA_TEXT_SCREEN_DUMP__

#include "java/util/ArrayList.txx"

class RGBImageUncompressed;
class VgaFont;

/**
A dump of the memory of the text mode of the VGA in its mode of 80 x 25
characters (at 0xB800:0000 on the PC): two bytes for each cell, row by row,
the character, in the code page of the screen, and its attribute, with the
color of the character in the low 4 bits, the color of the background in the
next 3 and the blink in the high one. Screens such as the ENDOOM lump of the
Doom engine are such dumps.

Its image is the one the VGA shows with a font of 8 pixels wide: each cell
is the glyph of its character, with its pixels in the color of the character
and the others in the color of the background, from the 16 colors of the
text mode. The image is meant to be shown scaled by a whole factor
(getScale) and with the nearest pixel, so that each of its pixels is a
square of the same size.

C++ port of Java's `vsdk.toolkit.render.raster.VgaTextScreenDump`.
*/
class VgaTextScreenDump
{
  public:
    static constexpr int COLUMNS = 80;
    static constexpr int ROWS = 25;
    static constexpr int SIZE = 2 * COLUMNS * ROWS;

  private:
    java::ArrayList<unsigned char> bytes;

  public:
    /**
    bytes has the SIZE bytes of the dump. Throws
    java::IllegalArgumentException when it has not.
    */
    explicit VgaTextScreenDump(const java::ArrayList<unsigned char> &inBytes);

    static int getColor(int index);
    int getCharacter(int column, int row) const;
    int getAttribute(int column, int row) const;
    int getForeground(int column, int row) const;
    int getBackground(int column, int row) const;
    bool isBlinking(int column, int row) const;
    static int getImageWidth(const VgaFont &font);
    static int getImageHeight(const VgaFont &font);
    /**
    C++ port note: the new image is owned by the caller
    */
    RGBImageUncompressed *computeImage(const VgaFont &font, bool blinkingShown) const;
    static int getScale(int imageWidth, int imageHeight, int viewportWidth, int viewportHeight);
    static int getOffset(int imageSize, int scale, int viewportSize);
};

#endif
