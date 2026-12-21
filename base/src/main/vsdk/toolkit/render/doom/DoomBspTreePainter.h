#ifndef __DOOM_BSP_TREE_PAINTER__
#define __DOOM_BSP_TREE_PAINTER__

#include "vsdk/toolkit/common/color/ColorRgb.h"

class DoomBspTreeLayout;
class Gizmo2DDrawList;

/**
Presents the BSP of a map of the Doom engine as a binary tree (the drawing of
DoomBspTreeLayout) in a view of pixels: the arcs from each node to its two
children as gray lines, and each box filled with its color, framed in dark
gray, with the index of its node (`12`) or of its sub sector (`s12`) in
black. The boxes of the selected nodes and of the selected leaves have a
thick frame of the color of their selection.

The view shows the drawing at a scale (pixels by unit of the drawing) with a
point of the drawing at its center; what is out of the view is left out, and
the indexes are left out when their font would be smaller than
MINIMUM_FONT_SIZE pixels.

The backends that draw the list are those of Gizmo2DDrawList
(`OpenGL4Gizmo2DDrawListRenderer`...).

C++ port of Java's `vsdk.toolkit.render.doom.DoomBspTreePainter`.
C++ port notes: the colors of the selections are pointers, nullptr where Java
gives null, with their count; the arrays of numbers are given in a
parameter, where Java returns them.
*/
class DoomBspTreePainter {
public:
    /// The size of the font of the indexes of the nodes and of the leaves, in units of the drawing
    static constexpr double NODE_FONT_SIZE = 13.0;
    static constexpr double LEAF_FONT_SIZE = 10.0;
    static constexpr int MINIMUM_FONT_SIZE = 7;
    /// The thickness of the frame of a selected node, in pixels
    static constexpr double SELECTION_WIDTH = 4.0;

private:
    /**
    The place of the drawing in the view
    */
    class View {
    private:
        double centerX;
        double centerY;
        double scale;
        double width;
        double height;

    public:
        View(double inCenterX, double inCenterY, double inScale,
             double inWidth, double inHeight);
        double getScale() const;
        double x(double drawingX) const;
        double y(double drawingY) const;
        bool sees(double left, double top, double right, double bottom) const;
    };

    DoomBspTreePainter();

    static const ColorRgb* selectionOf(const DoomBspTreeLayout& layout,
                                       int box,
                                       const ColorRgb* const* selections,
                                       int numberOfSelections);

    static void paintBox(Gizmo2DDrawList* out, const DoomBspTreeLayout& layout,
                         int box, const ColorRgb* selection, const View& view);

public:
    /**
    @param out list that receives the drawing, in pixels of the view from its
    upper left corner
    @param selections the color of the selection of each node (by its index
    among the nodes of the map), or nullptr for a node that is not selected;
    the array may be shorter than the nodes, or nullptr
    @param numberOfSelections the length of selections
    @param leafSelections the same for the leaves (by their index among the
    sub sectors of the map), or nullptr for none
    @param numberOfLeafSelections the length of leafSelections
    @param centerX the point of the drawing at the center of the view
    @param scale pixels by unit of the drawing
    */
    static void paintTree(Gizmo2DDrawList* out, const DoomBspTreeLayout& layout,
                          const ColorRgb* const* selections,
                          int numberOfSelections,
                          const ColorRgb* const* leafSelections,
                          int numberOfLeafSelections, double centerX,
                          double centerY, double scale, double viewWidth,
                          double viewHeight);

    /**
    The point of the drawing under a pixel of the view
    @param outPoint receives {x, y}
    */
    static void toDrawing(double pixelX, double pixelY, double centerX,
                          double centerY, double scale, double viewWidth,
                          double viewHeight, double outPoint[2]);
};

#endif
