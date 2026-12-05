#ifndef __LABEL_IMAGE_PROVIDER__
#define __LABEL_IMAGE_PROVIDER__

#include "java/lang/String.h"

class ColorRgb;
class RGBAImageUncompressed;

/**
Creates the images used by the renderers that draw text labels as textures
(viewport titles, axis names, the labels of the gizmos in the OpenGL and
WebGL adapters). It isolates the rendering classes from the technology used
to rasterize text (AWT fonts, FreeType, X11 fonts, a canvas...), which is
provided by the caller (see `LabelImageCache`).
*/
class LabelImageProvider {
public:
    /** Font size, in pixels, of the labels created without giving one. */
    static const int DEFAULT_FONT_SIZE = 14;

    virtual ~LabelImageProvider() {}

    /**
    @param text the text to draw
    @param color the color of the text
    @param fontSize the size of the font, in pixels
    @return an image with the text on transparent background, owned by the
    caller
    */
    virtual RGBAImageUncompressed* createLabelImage(const java::String& text,
        const ColorRgb& color, int fontSize) = 0;

    /**
    @param text the text to draw
    @param color the color of the text
    @return an image with the text with the default font size
    */
    RGBAImageUncompressed* createLabelImage(const java::String& text,
                                            const ColorRgb& color)
    {
        return createLabelImage(text, color, DEFAULT_FONT_SIZE);
    }
};

#endif
