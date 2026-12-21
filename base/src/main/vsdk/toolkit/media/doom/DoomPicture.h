#ifndef __VSDK_DOOM_PICTURE__
#define __VSDK_DOOM_PICTURE__

#include "java/util/ArrayList.txx"

class RGBColorPalette;
class RGBImageUncompressed;
class RGBAImageUncompressed;

/**
An image of the Doom engine: a patch, a flat, a sprite or a texture made of
patches. Each texel is an index in the palette, or is transparent. The
offsets place a patch or a sprite from its origin (the engine draws a patch
at x - leftOffset, y - topOffset); they are 0 for flats and textures.

Rows go from the top: the texel (x, y) is at y * width + x.
*/
class DoomPicture
{
  private:
    int width;
    int height;
    int leftOffset;
    int topOffset;
    java::ArrayList<unsigned char> indexes;
    // 1 for an opaque texel, 0 for a transparent one
    java::ArrayList<unsigned char> opaque;

    static void paletteBytes(const RGBColorPalette &palette, unsigned char *rgb);

  public:
    /**
    An empty picture, of 0 x 0 texels
    */
    DoomPicture();
    /**
    indexes and opaque have width * height values
    */
    DoomPicture(int inWidth, int inHeight, int inLeftOffset, int inTopOffset,
                const java::ArrayList<unsigned char> &inIndexes, const java::ArrayList<unsigned char> &inOpaque);

    int getWidth() const;
    int getHeight() const;
    int getLeftOffset() const;
    int getTopOffset() const;
    bool isEmpty() const;
    int getIndex(int x, int y) const;
    bool isOpaque(int x, int y) const;
    /**
    Whether some texel is transparent
    */
    bool hasTransparency() const;

    /**
    The colors of the texels in the palette, black where they are transparent; owned by the caller
    */
    RGBImageUncompressed *exportToRgbImage(const RGBColorPalette &palette) const;

    /**
    The colors of the texels in the palette, with an alpha of 0 where they are transparent and of 255 elsewhere;
    owned by the caller
    */
    RGBAImageUncompressed *exportToRgbaImage(const RGBColorPalette &palette) const;
};

inline int DoomPicture::getWidth() const
{
    return width;
}

inline int DoomPicture::getHeight() const
{
    return height;
}

inline int DoomPicture::getLeftOffset() const
{
    return leftOffset;
}

inline int DoomPicture::getTopOffset() const
{
    return topOffset;
}

inline bool DoomPicture::isEmpty() const
{
    return width == 0 || height == 0;
}

inline int DoomPicture::getIndex(int x, int y) const
{
    return indexes.get(y * width + x);
}

inline bool DoomPicture::isOpaque(int x, int y) const
{
    return opaque.get(y * width + x) != 0;
}

#endif
