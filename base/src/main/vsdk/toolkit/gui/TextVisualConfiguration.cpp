#include "vsdk/toolkit/gui/TextVisualConfiguration.h"

TextVisualConfiguration::TextVisualConfiguration() :
    fontName(""), fontSize(16), foregroundColor(1, 1, 1),
    backgroundColor(0, 0, 0), borderSize(1)
{
}

const java::String& TextVisualConfiguration::getFontName() const { return fontName; }
void TextVisualConfiguration::setFontName(const java::String& value) { fontName = value; }
int TextVisualConfiguration::getFontSize() const { return fontSize; }
void TextVisualConfiguration::setFontSize(int value) { fontSize = value; }

const ColorRgb& TextVisualConfiguration::getForegroundColor() const
{
    return foregroundColor;
}

void TextVisualConfiguration::setForegroundColor(const ColorRgb& value)
{
    foregroundColor = value;
}

const ColorRgb& TextVisualConfiguration::getBackgroundColor() const
{
    return backgroundColor;
}

void TextVisualConfiguration::setBackgroundColor(const ColorRgb& value)
{
    backgroundColor = value;
}

java::HashMap<java::String, RGBAImageUncompressed*>&
TextVisualConfiguration::getCharacterSprites()
{
    return characterSprites;
}

int TextVisualConfiguration::getBorderSize() const { return borderSize; }
void TextVisualConfiguration::setBorderSize(int value) { borderSize = value; }
