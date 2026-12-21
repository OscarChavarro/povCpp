#ifndef __VSDK_IMAGE_PERSISTENCE_PCX__
#define __VSDK_IMAGE_PERSISTENCE_PCX__

#include "java/util/ArrayList.txx"

class PersistenceElement;
class RGBColorPalette;

/**
Writes an image of 256 indexed colors as a PCX file (version 5, one plane of 8 bits, run length encoded), as the
screenshots of the Doom engine: the header of HEADER_SIZE bytes, each index alone (an index with its two high bits
set goes after a run of 1, 0xC1), then PALETTE_MARKER and the 256 colors of the palette, 3 bytes each.
*/
class ImagePersistencePcx
{
  public:
    static constexpr int HEADER_SIZE = 128;
    static constexpr int PALETTE_MARKER = 0x0C;
    static constexpr int COLORS = 256;

  private:
    static void addShort(java::ArrayList<unsigned char> &bytes, int value);
    static void addZeros(java::ArrayList<unsigned char> &bytes, int count);
    static int toByte(double component);

  public:
    /**
    Writes the image of width x height indexes, row by row, with the first COLORS colors of the palette. Throws
    java::IOException when a write fails.
    */
    static void exportIndexedImage(PersistenceElement &out, const java::ArrayList<unsigned char> &indexes, int width,
                                   int height, const RGBColorPalette &palette);
};

#endif
