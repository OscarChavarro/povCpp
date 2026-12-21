#include "java/lang/IllegalArgumentException.h"
#include "java/lang/Math.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/media/RGBImageUncompressed.h"
#include "vsdk/toolkit/media/VgaFont.h"
#include "vsdk/toolkit/render/raster/VgaTextScreenDump.h"

constexpr int VgaTextScreenDump::COLUMNS;
constexpr int VgaTextScreenDump::ROWS;
constexpr int VgaTextScreenDump::SIZE;

namespace
{
// The 16 colors of the text mode of the VGA (those of the CGA), 0xRRGGBB
const int COLORS[16] = {
    0x000000, 0x0000AA, 0x00AA00, 0x00AAAA, 0xAA0000, 0xAA00AA, 0xAA5500, 0xAAAAAA,
    0x555555, 0x5555FF, 0x55FF55, 0x55FFFF, 0xFF5555, 0xFF55FF, 0xFFFF55, 0xFFFFFF};
}

VgaTextScreenDump::VgaTextScreenDump(const java::ArrayList<unsigned char> &inBytes)
    : bytes(inBytes)
{
    if (inBytes.size() != SIZE)
    {
        throw java::IllegalArgumentException(java::String("VgaTextScreenDump: ") +
                                             java::String::valueOf(static_cast<long>(inBytes.size())) +
                                             " bytes are not a screen of " +
                                             java::String::valueOf(static_cast<long>(SIZE)));
    }
}

/**
The color index (0 to 15) of the palette of the text mode, as 0xRRGGBB
*/
int VgaTextScreenDump::getColor(int index)
{
    return COLORS[index];
}

int VgaTextScreenDump::getCharacter(int column, int row) const
{
    return bytes.get(2 * (row * COLUMNS + column));
}

int VgaTextScreenDump::getAttribute(int column, int row) const
{
    return bytes.get(2 * (row * COLUMNS + column) + 1);
}

/**
The color of the character, from 0 to 15
*/
int VgaTextScreenDump::getForeground(int column, int row) const
{
    return getAttribute(column, row) & 0x0F;
}

/**
The color of the background, from 0 to 7
*/
int VgaTextScreenDump::getBackground(int column, int row) const
{
    return (getAttribute(column, row) >> 4) & 0x07;
}

bool VgaTextScreenDump::isBlinking(int column, int row) const
{
    return (getAttribute(column, row) & 0x80) != 0;
}

/**
The width of the image of the screen, in pixels
*/
int VgaTextScreenDump::getImageWidth(const VgaFont & /*font*/)
{
    return COLUMNS * VgaFont::GLYPH_WIDTH;
}

/**
The height of the image of the screen, in pixels
*/
int VgaTextScreenDump::getImageHeight(const VgaFont &font)
{
    return ROWS * font.getGlyphHeight();
}

/**
The image of the screen, its first row the top one
@param font the font of the characters
@param blinkingShown false for the half of the blink in which the
characters that blink are not shown, only their background
@return a new image of getImageWidth(font) x getImageHeight(font) pixels
*/
RGBImageUncompressed *VgaTextScreenDump::computeImage(const VgaFont &font, bool blinkingShown) const
{
    const int glyphHeight = font.getGlyphHeight();
    RGBImageUncompressed *image = new RGBImageUncompressed();
    image->init(getImageWidth(font), getImageHeight(font));
    for (int row = 0; row < ROWS; row++)
    {
        for (int column = 0; column < COLUMNS; column++)
        {
            const int character = getCharacter(column, row);
            const int foreground = COLORS[getForeground(column, row)];
            const int background = COLORS[getBackground(column, row)];
            const bool shown = blinkingShown || !isBlinking(column, row);
            for (int y = 0; y < glyphHeight; y++)
            {
                for (int x = 0; x < VgaFont::GLYPH_WIDTH; x++)
                {
                    const int color = shown && font.isSet(character, x, y) ? foreground : background;
                    image->putPixel(column * VgaFont::GLYPH_WIDTH + x, row * glyphHeight + y,
                                    static_cast<char>((color >> 16) & 0xFF), static_cast<char>((color >> 8) & 0xFF),
                                    static_cast<char>(color & 0xFF));
                }
            }
        }
    }
    return image;
}

/**
The largest whole factor by which an image fits in a viewport, and 1 when
not even the image fits
*/
int VgaTextScreenDump::getScale(int imageWidth, int imageHeight, int viewportWidth, int viewportHeight)
{
    return java::Math::max(1, java::Math::min(viewportWidth / imageWidth, viewportHeight / imageHeight));
}

/**
The first pixel, along one axis of the viewport, of an image of imageSize
pixels scaled by scale and centered in viewportSize pixels (negative when
the image does not fit)
*/
int VgaTextScreenDump::getOffset(int imageSize, int scale, int viewportSize)
{
    // Java's Math.floorDiv: the quotient rounded down, also for a negative space
    const int space = viewportSize - imageSize * scale;
    int offset = space / 2;
    if (space % 2 != 0 && space < 0)
    {
        offset--;
    }
    return offset;
}
