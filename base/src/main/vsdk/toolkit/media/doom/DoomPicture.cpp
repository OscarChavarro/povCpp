#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/media/RGBColorPalette.h"
#include "vsdk/toolkit/media/RGBAImageUncompressed.h"
#include "vsdk/toolkit/media/RGBImageUncompressed.h"
#include "vsdk/toolkit/media/doom/DoomPicture.h"

DoomPicture::DoomPicture()
    : width(0), height(0), leftOffset(0), topOffset(0), indexes(), opaque()
{
}

DoomPicture::DoomPicture(int inWidth, int inHeight, int inLeftOffset, int inTopOffset,
                         const java::ArrayList<unsigned char> &inIndexes,
                         const java::ArrayList<unsigned char> &inOpaque)
    : width(inWidth), height(inHeight), leftOffset(inLeftOffset), topOffset(inTopOffset), indexes(inIndexes),
      opaque(inOpaque)
{
}

bool DoomPicture::hasTransparency() const
{
    for (int i = 0; i < opaque.size(); i++)
    {
        if (opaque.get(i) == 0)
        {
            return true;
        }
    }
    return false;
}

/**
The bytes of each color of the palette, 256 * 3 (getColorAt gives a copy)
*/
void DoomPicture::paletteBytes(const RGBColorPalette &palette, unsigned char *rgb)
{
    for (int i = 0; i < palette.size() && i < 256; i++)
    {
        const ColorRgb *color = palette.getColorAt(i);
        if (color != nullptr)
        {
            rgb[i * 3] = static_cast<unsigned char>(color->r() * 255.0 + 0.5);
            rgb[i * 3 + 1] = static_cast<unsigned char>(color->g() * 255.0 + 0.5);
            rgb[i * 3 + 2] = static_cast<unsigned char>(color->b() * 255.0 + 0.5);
        }
        delete color;
    }
}

RGBImageUncompressed *DoomPicture::exportToRgbImage(const RGBColorPalette &palette) const
{
    unsigned char rgb[256 * 3] = {};
    paletteBytes(palette, rgb);
    RGBImageUncompressed *image = new RGBImageUncompressed();
    image->init(width, height);
    for (int y = 0; y < height; y++)
    {
        for (int x = 0; x < width; x++)
        {
            const int i = isOpaque(x, y) ? getIndex(x, y) * 3 : -1;
            if (i < 0)
            {
                image->putPixel(x, y, 0, 0, 0);
                continue;
            }
            image->putPixel(x, y, static_cast<char>(rgb[i]), static_cast<char>(rgb[i + 1]),
                            static_cast<char>(rgb[i + 2]));
        }
    }
    return image;
}

RGBAImageUncompressed *DoomPicture::exportToRgbaImage(const RGBColorPalette &palette) const
{
    unsigned char rgb[256 * 3] = {};
    paletteBytes(palette, rgb);
    RGBAImageUncompressed *image = new RGBAImageUncompressed();
    image->init(width, height);
    for (int y = 0; y < height; y++)
    {
        for (int x = 0; x < width; x++)
        {
            if (!isOpaque(x, y))
            {
                image->putPixel(x, y, 0, 0, 0, 0);
                continue;
            }
            const int i = getIndex(x, y) * 3;
            image->putPixel(x, y, static_cast<char>(rgb[i]), static_cast<char>(rgb[i + 1]),
                            static_cast<char>(rgb[i + 2]), static_cast<char>(255));
        }
    }
    return image;
}
