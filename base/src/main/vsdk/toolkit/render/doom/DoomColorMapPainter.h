#ifndef __DOOM_COLOR_MAP_PAINTER__
#define __DOOM_COLOR_MAP_PAINTER__

#include "vsdk/toolkit/render/RGBColorPalettePainter.h"

class DoomColorMap;
class Gizmo2DDrawList;
class RGBColorPalette;

/**
Presents a `DoomColorMap` as 2D overlay primitives (see `Gizmo2DDrawList`),
for a HUD over a viewport: the bar of a palette A (`RGBColorPalettePainter`)
and, at its right, the bar of the palette B that the map gives
(`DoomColorMap::remap`), with "A", a hollow arrow and "B" over them. Band i of
B is the color of A at the index that the map gives to i: the color that the
Doom engine draws for a texel i under the light of the map. Both bars take
the height of the bar of a palette, and B stands where that bar stands.

The backends that draw the list are the `DoomColorMapRenderer`s of each
adapter (`OpenGL4DoomColorMapRenderer`...).

C++ counterpart of Java's `vsdk.toolkit.render.doom.DoomColorMapPainter`.
*/
class DoomColorMapPainter {
public:
    static constexpr int BAR_GAP = 48;
    static constexpr int FONT_SIZE = RGBColorPalettePainter::FONT_SIZE;
    static constexpr double ARROW_LENGTH = 28.0;
    static constexpr double ARROW_HEAD_LENGTH = 10.0;
    static constexpr double ARROW_HEAD_HALF_HEIGHT = 7.0;
    static constexpr double ARROW_SHAFT_HALF_HEIGHT = 3.0;
    static constexpr double ARROW_LINE_WIDTH = 2.0;

    /**
    Adds the bars of a palette and of the palette that a map gives it.
    @param out list that receives the primitives, in pixels of the viewport
    from its upper left corner
    @param original the palette A (one of PLAYPAL)
    @param map the light map applied to it
    @param viewportWidth width of the viewport, in pixels
    @param viewportHeight height of the viewport, in pixels
    */
    static void paint(Gizmo2DDrawList* out, const RGBColorPalette* original,
                      const DoomColorMap& map, int viewportWidth,
                      int viewportHeight);

private:
    DoomColorMapPainter();

    /// The outline of a hollow arrow that points to the right, centered at (x, y)
    static void addArrow(Gizmo2DDrawList* out, double x, double y);
};

#endif
