#ifndef __DOOM_SECTOR_REACH_REJECTION_TABLE_PAINTER__
#define __DOOM_SECTOR_REACH_REJECTION_TABLE_PAINTER__

#include "vsdk/toolkit/common/color/ColorRgb.h"

class DoomSectorReachRejectionTable;
class Gizmo2DDrawList;

/**
Presents the REJECT matrix of a map of the Doom engine
(DoomSectorReachRejectionTable) in a view of pixels: a square of N x N cells
for the N sectors of the map, one row for each sector where a monster is
(from) and one column for each sector of its target (to). In the drawing the
cell (from, to) is the square of one unit from (to, from) to
(to + 1, from + 1).

A set bit (the reach is rejected: the engine does not check the line of
sight) is red, a clear bit (the engine checks it) is pale green, a cell of
the diagonal (a sector and itself, which says nothing) is gray, and a cell
whose bit is not in a short lump is light gray. The cells of a row of the
same color side by side are one rectangle. Over them go thin white lines
between the cells when they are at least GRID_SIZE pixels wide, the indexes
of the rows at the left of the matrix and those of the columns over it, at a
step that leaves room between them (always those of the selected cell, in
orange), and the selected cell framed in yellow and black.

The view shows the drawing at a scale (pixels by unit of the drawing) with a
point of the drawing at its center, as DoomBspTreePainter does; what is out
of the view is left out. The backends that draw the list are those of
Gizmo2DDrawList (`OpenGL4Gizmo2DDrawListRenderer`...).

C++ port of Java's `vsdk.toolkit.render.doom.DoomSectorReachRejectionTablePainter`.
C++ port notes: getCellColor gives a reference to one of the colors of the
painter, so that two cells of the same color give the same object, as in
Java; the arrays of numbers are given in a parameter, where Java returns
them.
*/
class DoomSectorReachRejectionTablePainter {
public:
    /// What pickCell gives for a point out of the matrix or on its diagonal
    static constexpr int NO_CELL = -1;
    /// The size of the font of the indexes, in pixels
    static constexpr int FONT_SIZE = 11;
    /// The smallest width of a cell, in pixels, with the lines between the cells
    static constexpr double GRID_SIZE = 6.0;
    /// The thickness of the frame of the selected cell, and its smallest side, in pixels
    static constexpr double SELECTION_WIDTH = 3.0;
    static constexpr double SELECTION_SIZE = 10.0;
    /// The distance from the matrix to its indexes, in pixels
    static constexpr double LABEL_GAP = 4.0;

private:
    DoomSectorReachRejectionTablePainter();

    static void paintIndexes(Gizmo2DDrawList* out, int count, int selectedFrom,
                             int selectedTo, double left, double top,
                             double scale, int viewWidth, int viewHeight);

    static void paintIndex(Gizmo2DDrawList* out, int index, double x, double y,
                           const ColorRgb& color, int viewWidth,
                           int viewHeight);

    static void paintFrame(Gizmo2DDrawList* out, double x, double y,
                           double size, const ColorRgb& color, double width);

    static double toView(double drawing, double center, double scale,
                         int viewSize);

public:
    /**
    @param out list that receives the drawing, in pixels of the view from its
    upper left corner
    @param selectedFrom the row of the selected cell, or -1 for none
    @param selectedTo the column of the selected cell, or -1 for none
    @param centerX the point of the drawing at the center of the view
    @param scale pixels by unit of the drawing
    */
    static void paintTable(Gizmo2DDrawList* out,
                           const DoomSectorReachRejectionTable& table,
                           int selectedFrom, int selectedTo, double centerX,
                           double centerY, double scale, int viewWidth,
                           int viewHeight);

    /**
    The color of a cell: REJECTED_COLOR, CHECKED_COLOR, DIAGONAL_COLOR or
    MISSING_COLOR
    @param from the row of the cell
    @param to the column of the cell
    */
    static const ColorRgb& getCellColor(
        const DoomSectorReachRejectionTable& table, int from, int to);

    /**
    The cell of the matrix under a point of the drawing
    @return from * N + to for the N sectors of the table, or NO_CELL out of
    the matrix and on its diagonal
    */
    static int pickCell(const DoomSectorReachRejectionTable& table, double x,
                        double y);

    /**
    The point of the drawing under a pixel of the view
    @param outPoint receives {x, y}
    */
    static void toDrawing(double pixelX, double pixelY, double centerX,
                          double centerY, double scale, int viewWidth,
                          int viewHeight, double outPoint[2]);

    /**
    The distance between two indexes of the rows or of the columns that
    leaves room between them: 1, 2, 5, 10, 20...
    @param scale pixels by unit of the drawing
    @param room the pixels that an index needs
    */
    static int getIndexStep(double scale, double room);
};

#endif
