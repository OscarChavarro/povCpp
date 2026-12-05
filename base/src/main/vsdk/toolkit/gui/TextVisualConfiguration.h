#ifndef __TEXT_VISUAL_CONFIGURATION__
#define __TEXT_VISUAL_CONFIGURATION__

#include "java/lang/String.h"
#include "java/util/HashMap.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/gui/PresentationElement.h"
#include "vsdk/toolkit/media/RGBAImageUncompressed.h"

/**
Visual characteristics for text rendering: font, colors, border and the
images of the characters already drawn with them.

C++ port note: an empty font name stands for Java's null one, and the
configuration does not own the character images; whoever puts them deletes
them.
*/
class TextVisualConfiguration : public PresentationElement {
private:
    java::String fontName;
    int fontSize;
    ColorRgb foregroundColor;
    ColorRgb backgroundColor;
    int borderSize;
    java::HashMap<java::String, RGBAImageUncompressed*> characterSprites;

public:
    TextVisualConfiguration();
    virtual ~TextVisualConfiguration() {}

    const java::String& getFontName() const;
    void setFontName(const java::String& fontName);
    int getFontSize() const;
    void setFontSize(int fontSize);
    const ColorRgb& getForegroundColor() const;
    void setForegroundColor(const ColorRgb& foregroundColor);
    const ColorRgb& getBackgroundColor() const;
    void setBackgroundColor(const ColorRgb& backgroundColor);
    java::HashMap<java::String, RGBAImageUncompressed*>& getCharacterSprites();
    int getBorderSize() const;
    void setBorderSize(int borderSize);
};

#endif
