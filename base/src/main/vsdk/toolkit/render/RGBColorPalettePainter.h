#ifndef __RGB_COLOR_PALETTE_PAINTER__
#define __RGB_COLOR_PALETTE_PAINTER__

#include "java/lang/String.h"
#include "vsdk/toolkit/render/gizmo/InputGizmo2DPainter.h"

class ColorRgb;
class Gizmo2DDrawList;
class RGBColorPalette;

/**
Presents an `RGBColorPalette` as 2D overlay primitives (see
`Gizmo2DDrawList`), for a HUD over a viewport: a vertical bar made of one
horizontal band per color, from the first color at the top to the last one
at the bottom, framed by a white rectangle, with the name of the palette
over it. The bar takes `HEIGHT_FRACTION` of the height of the viewport and
stands near its right edge. When a color is selected, two white triangles at
the sides of the bar point to its band, and its code (`#RRGGBB`, see
`colorCode`) is written at the left of the left triangle: the color is
shown inside the palette that gives it its meaning.

The backends that draw the list are the `RGBColorPaletteRenderer`s of each
adapter (`OpenGL4RGBColorPaletteRenderer`...).

C++ counterpart of Java's `vsdk.toolkit.render.RGBColorPalettePainter`.
*/
class RGBColorPalettePainter {
public:
    static constexpr double HEIGHT_FRACTION = 0.8;
    static constexpr int MINIMUM_BAR_WIDTH = 24;
    static constexpr double BAR_WIDTH_FRACTION = 0.04;
    static constexpr int RIGHT_MARGIN = 48;
    static constexpr int BORDER_GAP = 2;
    static constexpr double BORDER_WIDTH = 2.0;
    static constexpr int TRIANGLE_SIZE = 12;
    static constexpr int TRIANGLE_GAP = 4;
    static constexpr int FONT_SIZE = 20;
    static constexpr int CODE_GAP = 6;

    /**
    Adds the bar of a palette to a list (nothing for an empty palette).
    @param out list that receives the primitives, in pixels of the viewport
    from its upper left corner
    @param palette the palette to present
    @param name the name written over the bar, such as `"palette[0]"`
    @param selectedColor the index of the color the triangles point to, or
    -1 for none
    @param viewportWidth width of the viewport, in pixels
    @param viewportHeight height of the viewport, in pixels
    @param measurer measures the code of the selected color as the backend
    draws it, to end it beside the left triangle
    */
    static void paint(Gizmo2DDrawList* out, const RGBColorPalette* palette,
                      const java::String& name, int selectedColor,
                      int viewportWidth, int viewportHeight,
                      const InputGizmo2DPainter::TextMeasurer& measurer);

    /**
    @return the code of a color, `#RRGGBB`, with two uppercase hexadecimal
    digits for each component (from 0 to 1 in the color, 00 to FF in the code)
    */
    static java::String colorCode(const ColorRgb& color);

    /// @return the height of the bar of a palette in a viewport
    static double getBarHeight(int viewportHeight);

    /// @return the width of the bar of a palette in a viewport
    static int getBarWidth(int viewportHeight);

    /**
    Adds the bands of the colors of a palette, from the first one at the top,
    and the white frame around them (nothing for an empty palette).
    @param out list that receives the primitives
    @param palette the palette
    @param left left pixel of the bar
    @param top upper pixel of the bar
    @param barWidth width of the bar, in pixels
    @param barHeight height of the bar, in pixels
    */
    static void paintBar(Gizmo2DDrawList* out, const RGBColorPalette* palette,
                         int left, double top, int barWidth,
                         double barHeight);

private:
    static void hexByte(double component, char* out);
    static void addFrame(Gizmo2DDrawList* out, double x, double y,
                         double width, double height);
    static void addPointers(Gizmo2DDrawList* out, int left, int barWidth,
                            double y);
};

#endif
