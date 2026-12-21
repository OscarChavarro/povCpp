#include "vsdk/toolkit/gui/window/PixelFormat.h"

PixelFormat::PixelFormat(int inBytesPerPixel, bool inSwapBytes, unsigned int redMask, unsigned int greenMask,
                         unsigned int blueMask)
    : bytesPerPixel(inBytesPerPixel), swapBytes(inSwapBytes), redShift(0), redBits(0), greenShift(0), greenBits(0),
      blueShift(0), blueBits(0)
{
    maskBits(redMask, redShift, redBits);
    maskBits(greenMask, greenShift, greenBits);
    maskBits(blueMask, blueShift, blueBits);
}

/**
The first bit and the number of bits of a color mask.
*/
void PixelFormat::maskBits(unsigned int mask, int &shift, int &bits)
{
    shift = 0;
    bits = 0;
    if (mask == 0)
    {
        return;
    }
    while ((mask & 1U) == 0)
    {
        mask >>= 1;
        shift++;
    }
    while ((mask & 1U) != 0)
    {
        mask >>= 1;
        bits++;
    }
}

/**
An 8-bit channel in a mask, as the blitters of SDL convert it: the low bits dropped for fewer bits, the high bits
repeated for more (ARGB2101010).
*/
unsigned int PixelFormat::channel(unsigned int value, int shift, int bits)
{
    if (bits <= 8)
    {
        return (value >> (8 - bits)) << shift;
    }
    return ((value << (bits - 8)) | (value >> (16 - bits))) << shift;
}

/**
The pixel for a color 0xRRGGBB (SDL_MapRGB).
*/
unsigned int PixelFormat::mapColor(unsigned int rgb) const
{
    unsigned int pixel = channel((rgb >> 16) & 0xFFU, redShift, redBits) |
                         channel((rgb >> 8) & 0xFFU, greenShift, greenBits) | channel(rgb & 0xFFU, blueShift, blueBits);
    if (swapBytes)
    {
        if (bytesPerPixel == 4)
        {
            pixel = (pixel >> 24) | ((pixel >> 8) & 0xFF00U) | ((pixel << 8) & 0xFF0000U) | (pixel << 24);
        }
        else
        {
            pixel = ((pixel >> 8) & 0xFFU) | ((pixel & 0xFFU) << 8);
        }
    }
    return pixel;
}
