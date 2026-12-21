#include "java/io/IOException.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/PersistenceElement.h"
#include "vsdk/toolkit/io/image/VgaFontPersistence.h"
#include "vsdk/toolkit/media/VgaFont.h"

constexpr int VgaFontPersistence::MAXIMUM_GLYPH_HEIGHT;
constexpr const char *VgaFontPersistence::FONT_TYPE;

VgaFont *VgaFontPersistence::importFont(PersistenceElement &in, int length)
{
    const int glyphHeight = length / VgaFont::GLYPHS;
    if (length % VgaFont::GLYPHS != 0 || glyphHeight < 1 || glyphHeight > MAXIMUM_GLYPH_HEIGHT)
    {
        throw java::IOException(java::String("VgaFontPersistence: ") +
                                java::String::valueOf(static_cast<long>(length)) + " bytes are not a font");
    }
    java::ArrayList<unsigned char> rows;
    for (int i = 0; i < length; i++)
    {
        rows.add(0);
    }
    PersistenceLabel *label = in.startLabel(FONT_TYPE, "font");
    const int status = in.readBytes(&rows.get(0), 0, length);
    in.endLabel(label);
    if (status != PERSISTENCE_OK)
    {
        throw java::IOException("VgaFontPersistence: can not read the font");
    }
    return new VgaFont(rows, glyphHeight);
}
