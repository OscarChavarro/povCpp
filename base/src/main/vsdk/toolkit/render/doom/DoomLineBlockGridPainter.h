#ifndef __DOOM_LINE_BLOCK_GRID_PAINTER__
#define __DOOM_LINE_BLOCK_GRID_PAINTER__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector2Di.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"

class Bounds2Di;
class Camera;
class CameraRaySampler;
class ColorRgb;
class DoomLineBlockGrid;
class DoomMap;
class Gizmo2DDrawList;
class Gizmo3DDrawList;

/**
Presents the BLOCKMAP of a map of the Doom engine (DoomLineBlockGrid) as a
figure of the XY plane at a height of the map:

- the grid: a thin gray line between its blocks, a white border, and a white
  square at its origin with `origin (x, y)` beside it;
- the selected blocks, filled with a veil of cyan and framed in cyan, with
  their numbers (`block 37`) inside their lower left corners;
- the lines of their lists (or of every list, for the whole grid): yellow the
  two sided ones and red the one sided ones, which stop every body, and white
  the line of a selected word; with their numbers beside their middles, when
  some blocks are selected.

Every part is made of triangles of the plane z = height, as wide in pixels at
any distance as its constant says (DoomBspNodePainter::addBand), added in that
order, so that a backend that draws them without the depth test, in their
order, puts each one over the ones before it.

The HUD (paintHud) writes the grid, or the selected blocks and their lists, in
the upper left corner of the view, under the name of the map, where the table
of a leaf goes (DoomBspLeafPainter).

The backends that draw the lists are the `DoomLineBlockGridRenderer`s of each
adapter (`OpenGL4DoomLineBlockGridRenderer`...).

C++ port of Java's `vsdk.toolkit.render.doom.DoomLineBlockGridPainter`.
*/
class DoomLineBlockGridPainter {
public:
    /// The thickness of the lines between the blocks and of the border of the grid, in pixels
    static constexpr double GRID_WIDTH = 1.0;
    static constexpr double BORDER_WIDTH = 2.0;
    /// The thickness of the frame of a selected block, in pixels
    static constexpr double BLOCK_FRAME_WIDTH = 3.0;
    /// The opacity of the veil of a selected block
    static constexpr double BLOCK_VEIL_OPACITY = 0.25;
    /// The thickness of the lines of every list, and of the lines of the lists of the selected blocks, in pixels
    static constexpr double LINE_WIDTH = 2.0;
    static constexpr double BLOCK_LINE_WIDTH = 5.0;
    /// The side of the square of the origin, in pixels
    static constexpr double ORIGIN_SIZE = 12.0;
    static constexpr int FONT_SIZE = 18;
    /// The distance from a point to its words, in pixels
    static constexpr double LABEL_GAP = 6.0;
    /// The most numbers of lines in a row of the HUD
    static constexpr int NUMBERS_PER_ROW = 12;

private:
    DoomLineBlockGridPainter();

    static void addHudRows(java::ArrayList<java::String>* rows,
                           java::ArrayList<ColorRgb>* colors,
                           const DoomLineBlockGrid& grid, const DoomMap& map,
                           int block, int list, int word);

    /**
    What a word of a list is: a line, the head of the list or its end
    */
    static java::String wordName(const DoomLineBlockGrid& grid, int list,
                                 int word);

    static void addNumberRows(java::ArrayList<java::String>* rows,
                              java::ArrayList<ColorRgb>* colors,
                              const java::String& title,
                              const java::ArrayList<int>& numbers,
                              const ColorRgb& color);

    static java::String numbers(const java::ArrayList<int>& numbers,
                                int first, int last);

    static java::String pointName(const Vector2Di& point);

    static void addRow(java::ArrayList<java::String>* rows,
                       java::ArrayList<ColorRgb>* colors,
                       const java::String& row, const ColorRgb& color);

    static void addLabel(Gizmo2DDrawList* out, double x, double y,
                         double height, Camera* camera,
                         const java::String& text, const ColorRgb& color);

    static void addAll(Gizmo3DDrawList* out,
                       java::ArrayList<Vector3Dd>* triangles,
                       const ColorRgb& color, double opacity);

    static void addLine(java::ArrayList<Vector3Dd>* triangles,
                        const DoomMap& map, int line, double height,
                        double width, const CameraRaySampler& view,
                        double near);

    /**
    The four sides of a box, each one longer by half its width at both ends,
    so that the corners are closed
    */
    static void addFrame(java::ArrayList<Vector3Dd>* triangles,
                         const Bounds2Di& bounds, double height, double width,
                         const CameraRaySampler& view, double near);

    static void addSquare(java::ArrayList<Vector3Dd>* triangles,
                          const Vector2Dd& center, double half, double height);

    static void addQuadrilateral(java::ArrayList<Vector3Dd>* triangles,
                                 double height, const Vector2Dd& a,
                                 const Vector2Dd& b, const Vector2Dd& c,
                                 const Vector2Dd& d);

public:
    /**
    The blocks that a selection names: every block for the whole grid (both
    -1), one block for its offset, or the blocks that point to a list
    @param block the block of a selected offset, or -1
    @param list the index of a selected list
    (DoomLineBlockGrid::getListStarts), or -1
    */
    static java::ArrayList<int> getSelectedBlocks(
        const DoomLineBlockGrid& grid, int block, int list);

    /**
    The line of a selected word of a list: the number that it holds, or -1
    for the LIST_END, a word out of the list or no word
    @param list the index of the list (DoomLineBlockGrid::getListStarts)
    @param word the index of the word in the list, from its head, or -1
    */
    static int getSelectedLine(const DoomLineBlockGrid& grid, int list,
                               int word);

    /**
    Whether a line stops every body: it has no sector behind it, or none in
    front of it
    */
    static bool isOneSided(const DoomMap& map, int line);

    /**
    Adds the lines between the blocks, the border and the square of the
    origin.
    @param out list that receives the triangles, in map units
    @param height the height of the plane of the figure, in map units
    @param camera the camera that shows the map, with its vectors updated
    */
    static void paintGrid(Gizmo3DDrawList* out, const DoomLineBlockGrid& grid,
                          double height, const Camera* camera);

    /**
    Adds the veil and the frame of some blocks.
    @param out list that receives the triangles, in map units
    @param height the height of the plane of the figure, in map units
    @param camera the camera that shows the map, with its vectors updated
    */
    static void paintBlocks(Gizmo3DDrawList* out,
                            const DoomLineBlockGrid& grid,
                            const java::ArrayList<int>& blocks, double height,
                            const Camera* camera);

    /**
    Adds lines of a map: the two sided ones in yellow, then the one sided ones
    in red, then the selected one in white; numbers that are not lines of the
    map are left out.
    @param out list that receives the triangles, in map units
    @param selectedLine the line drawn in white, or -1
    @param width the thickness of the lines, in pixels: LINE_WIDTH or
    BLOCK_LINE_WIDTH
    @param height the height of the plane of the figure, in map units
    @param camera the camera that shows the map, with its vectors updated
    */
    static void paintLines(Gizmo3DDrawList* out, const DoomMap& map,
                           const java::ArrayList<int>& lines, int selectedLine,
                           double width, double height, const Camera* camera);

    /**
    Adds the words of the figure, or nothing for what is out of the view:
    `origin (x, y)` beside the square of the origin, the number of each
    selected block inside its lower left corner, and the number of each line
    beside its middle, of the color of the line.
    @param out list that receives the labels, in pixels of the viewport from
    its upper left corner
    @param blocks the selected blocks, none for the whole grid
    @param lines the lines whose numbers are written, none for no numbers
    @param selectedLine the line written in white, or -1
    @param height the height of the plane of the figure, in map units
    @param camera the camera that shows the map, with its vectors updated
    */
    static void paintLabels(Gizmo2DDrawList* out,
                            const DoomLineBlockGrid& grid, const DoomMap& map,
                            const java::ArrayList<int>& blocks,
                            const java::ArrayList<int>& lines,
                            int selectedLine, double height, Camera* camera);

    /**
    Writes the rows of getHudRows in the upper left corner of the view, each
    one of the color of what it says.
    */
    static void paintHud(Gizmo2DDrawList* out, const DoomLineBlockGrid& grid,
                         const DoomMap& map, int block, int list, int word);

    /**
    The rows of the HUD. For the whole grid (block and list -1): its size, its
    box and what the colors of the lines say. For a block or a list: the
    blocks, the list, its head, its one sided and two sided lines, and the
    selected word.
    @param block the block of a selected offset, or -1
    @param list the index of a selected list
    (DoomLineBlockGrid::getListStarts), or -1
    @param word the index of a selected word of the list, from its head, or -1
    */
    static java::ArrayList<java::String> getHudRows(
        const DoomLineBlockGrid& grid, const DoomMap& map, int block, int list,
        int word);
};

#endif
