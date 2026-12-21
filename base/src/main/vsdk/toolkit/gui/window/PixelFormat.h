#ifndef __PIXEL_FORMAT__
#define __PIXEL_FORMAT__

/**
The format of the pixels of a window, as the SDL_PixelFormat of SDL 2.0.20 for the formats with red, green and blue
masks: the bytes of a pixel (2 or 4), the masks of the channels and the byte order.  An empty format (no bytes) is
the one of a window that cannot be drawn.
*/
class PixelFormat
{
  private:
    int bytesPerPixel;
    bool swapBytes;
    int redShift;
    int redBits;
    int greenShift;
    int greenBits;
    int blueShift;
    int blueBits;

    static void maskBits(unsigned int mask, int &shift, int &bits);
    static unsigned int channel(unsigned int value, int shift, int bits);

  public:
    PixelFormat();

    /**
    The pixels of inBytesPerPixel bytes with the masks of the channels; inSwapBytes when the bytes are written in the
    order that is not the one of this machine.
    */
    PixelFormat(int inBytesPerPixel, bool inSwapBytes, unsigned int redMask, unsigned int greenMask,
                unsigned int blueMask);

    PixelFormat(const PixelFormat &other);

    PixelFormat &operator=(const PixelFormat &other);

    int getBytesPerPixel() const;

    bool isEmpty() const;

    bool isRgb888() const;

    unsigned int mapColor(unsigned int rgb) const;
};

inline PixelFormat::PixelFormat()
    : bytesPerPixel(0), swapBytes(false), redShift(0), redBits(0), greenShift(0), greenBits(0), blueShift(0),
      blueBits(0)
{
}

inline PixelFormat::PixelFormat(const PixelFormat &other)
    : bytesPerPixel(other.bytesPerPixel), swapBytes(other.swapBytes), redShift(other.redShift),
      redBits(other.redBits), greenShift(other.greenShift), greenBits(other.greenBits), blueShift(other.blueShift),
      blueBits(other.blueBits)
{
}

inline PixelFormat &PixelFormat::operator=(const PixelFormat &other)
{
    bytesPerPixel = other.bytesPerPixel;
    swapBytes = other.swapBytes;
    redShift = other.redShift;
    redBits = other.redBits;
    greenShift = other.greenShift;
    greenBits = other.greenBits;
    blueShift = other.blueShift;
    blueBits = other.blueBits;
    return *this;
}

inline int PixelFormat::getBytesPerPixel() const
{
    return bytesPerPixel;
}

/**
True when the window cannot be drawn: the pixels are not of 2 or 4 bytes.
*/
inline bool PixelFormat::isEmpty() const
{
    return bytesPerPixel != 2 && bytesPerPixel != 4;
}

/**
True for the pixels 0x00RRGGBB of 4 bytes in the order of this machine: the format of the bilinear scaling.
*/
inline bool PixelFormat::isRgb888() const
{
    return bytesPerPixel == 4 && !swapBytes && redShift == 16 && redBits == 8 && greenShift == 8 && greenBits == 8 &&
           blueShift == 0 && blueBits == 8;
}

#endif
