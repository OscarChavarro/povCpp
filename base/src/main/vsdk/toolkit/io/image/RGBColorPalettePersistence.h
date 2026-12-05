#ifndef __RGB_COLOR_PALETTE_PERSISTENCE__
#define __RGB_COLOR_PALETTE_PERSISTENCE__

#include "java/io/InputStream.h"
#include "java/io/Reader.h"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
class RGBColorPalette;

/**
This class contains the persistence operations to load and save
RGBColorPalettes. The colors of the palettes have components between 0 and 1,
which are stored as bytes from 0 to 255.

Ownership: the caller owns the returned palette (which owns its colors).

Differences with the Java port: there are no exceptions, so a reading error
ends the stream.
*/
class RGBColorPalettePersistence : public FilePersistenceElement {
  public:
    /**
    This method reads a text formated stream in the style of GIMP
    palettes and from its data generates a RGBColorPalette. Each line that
    starts with three numbers, separated by blanks or commas, gives a color;
    the rest of the line (its name), the other lines and the comments, from
    `#` to the end of the line, are ignored.
    @return the RGBColorPalette builded from the source
    */
    static RGBColorPalette* importGimpPalette(java::Reader& source);

    /**
    This method reads a binary raw stream of consecutive RGB color values, a
    byte by component, up to its end, and closes it. An incomplete last color
    is ignored.
    @return the RGBColorPalette builded from the source
    */
    static RGBColorPalette* importRawPalette(java::InputStream& source);
};

#endif
