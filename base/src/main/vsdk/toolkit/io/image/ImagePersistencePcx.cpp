#include "java/io/IOException.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/io/PersistenceElement.h"
#include "vsdk/toolkit/io/image/ImagePersistencePcx.h"
#include "vsdk/toolkit/media/RGBColorPalette.h"

constexpr int ImagePersistencePcx::HEADER_SIZE;
constexpr int ImagePersistencePcx::PALETTE_MARKER;
constexpr int ImagePersistencePcx::COLORS;

/**
16 bits, little endian
*/
void ImagePersistencePcx::addShort(java::ArrayList<unsigned char> &bytes, int value)
{
    bytes.add(static_cast<unsigned char>(value & 0xFF));
    bytes.add(static_cast<unsigned char>((value >> 8) & 0xFF));
}

void ImagePersistencePcx::addZeros(java::ArrayList<unsigned char> &bytes, int count)
{
    for (int i = 0; i < count; i++)
    {
        bytes.add(0);
    }
}

/**
A component of a color, from 0.0 to 1.0, as a byte
*/
int ImagePersistencePcx::toByte(double component)
{
    const int value = static_cast<int>(component * 255.0 + 0.5);
    return value < 0 ? 0 : value > 255 ? 255
                                       : value;
}

/**
The bytes of the file are put together, then written at once
*/
void ImagePersistencePcx::exportIndexedImage(PersistenceElement &out, const java::ArrayList<unsigned char> &indexes,
                                             int width, int height, const RGBColorPalette &palette)
{
    java::ArrayList<unsigned char> bytes;

    // The header: the identifier, the version 5, the run length encoding and 8 bits for each pixel
    bytes.add(0x0A);
    bytes.add(5);
    bytes.add(1);
    bytes.add(8);
    // The window (from 0, 0 to width - 1, height - 1) and the resolution
    addShort(bytes, 0);
    addShort(bytes, 0);
    addShort(bytes, width - 1);
    addShort(bytes, height - 1);
    addShort(bytes, 1);
    addShort(bytes, 1);
    // The palette of the EGA, a reserved byte, one plane, the bytes of a line, a palette of colors and the filler
    addZeros(bytes, 48);
    bytes.add(0);
    bytes.add(1);
    addShort(bytes, width);
    addShort(bytes, 2);
    addZeros(bytes, 58);

    for (int i = 0; i < width * height; i++)
    {
        const unsigned char index = indexes.get(i);
        if ((index & 0xC0) == 0xC0)
        {
            bytes.add(0xC1);
        }
        bytes.add(index);
    }

    bytes.add(PALETTE_MARKER);
    for (int i = 0; i < COLORS; i++)
    {
        const ColorRgb *color = palette.getColorAt(i);
        bytes.add(static_cast<unsigned char>(color != nullptr ? toByte(color->r()) : 0));
        bytes.add(static_cast<unsigned char>(color != nullptr ? toByte(color->g()) : 0));
        bytes.add(static_cast<unsigned char>(color != nullptr ? toByte(color->b()) : 0));
        delete color;
    }

    if (out.writeBytes(&bytes.get(0), 0, static_cast<int>(bytes.size())) != PERSISTENCE_OK)
    {
        throw java::IOException("ImagePersistencePcx: can not write the image");
    }
}
