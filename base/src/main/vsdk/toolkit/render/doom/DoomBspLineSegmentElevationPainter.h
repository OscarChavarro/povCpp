#ifndef __DOOM_BSP_LINE_SEGMENT_ELEVATION_PAINTER__
#define __DOOM_BSP_LINE_SEGMENT_ELEVATION_PAINTER__

#include "java/lang/String.h"
#include "vsdk/toolkit/render/gizmo/InputGizmo2DPainter.h"

class DoomBspLineSegmentElevation;
class Gizmo2DDrawList;

/**
Marks the span of a line segment of the BSP (DoomBspLineSegmentElevation) over the elevation of the side of its line,
which DoomLineSideElevationPainter places in the upper right corner of the HUD: the line segment is a part of that wall,
so it is shown inside the whole wall, with the textures of the side where the engine places them.

paintSpan adds, over what the adapter drew for the side: a dark veil over the parts of the wall that are not of the line
segment, a cyan line across the wall at each cut of the BSP (where another line segment of the side starts or ends),
the white frame of the span, and under the frame the name of the line segment with its offset and its length
(`seg[202]  offset 64, length 128`). The adapters draw the elevation of the side with their
`DoomLineSideElevationRenderer` and then this list with their `Gizmo2DDrawListRenderer`, in the
`DoomBspLineSegmentElevationRenderer` of each one (`OpenGL4DoomBspLineSegmentElevationRenderer`...).

C++ port of Java's `vsdk.toolkit.render.doom.DoomBspLineSegmentElevationPainter`.

C++ port note: the arrays of numbers are given in a parameter, where Java returns them.
*/
class DoomBspLineSegmentElevationPainter {
public:
    static constexpr double SPAN_WIDTH = 4.0;
    static constexpr double CUT_WIDTH = 2.0;
    /// The opacity of the veil over the rest of the side
    static constexpr double VEIL_OPACITY = 0.65;
    /// The distance from the frame to the name under it, in pixels
    static constexpr int NAME_GAP = 8;

    /**
    The place of the span in the viewport.
    @param outRectangle receives its left, top, right and bottom, in pixels
    from the upper left corner of the viewport
    */
    static void calculateSpanRectangle(
        const DoomBspLineSegmentElevation& elevation, int viewportWidth,
        int viewportHeight, double outRectangle[4]);

    /**
    Adds the veil, the cuts, the frame of the span and the name of the line
    segment
    @param measurer measures the text as the backend draws it, to keep it in
    the viewport
    */
    static void paintSpan(Gizmo2DDrawList* out,
                          const DoomBspLineSegmentElevation& elevation,
                          int viewportWidth, int viewportHeight,
                          const InputGizmo2DPainter::TextMeasurer* measurer);

    /**
    The name of the line segment, its offset and its length in map units,
    such as "seg[202]  offset 64, length 128"
    */
    static java::String getName(const DoomBspLineSegmentElevation& elevation);

private:
    DoomBspLineSegmentElevationPainter();

    static void addVeil(Gizmo2DDrawList* out, double left, double top,
                        double right, double bottom);
};

#endif
