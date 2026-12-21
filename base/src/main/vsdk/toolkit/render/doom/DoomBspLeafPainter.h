#ifndef __DOOM_BSP_LEAF_PAINTER__
#define __DOOM_BSP_LEAF_PAINTER__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"

class Camera;
class CameraRaySampler;
class ColorRgb;
class DoomBspLeafBoundary;
class DoomMap;
class Gizmo2DDrawList;
class Gizmo3DDrawList;

/**
Presents a leaf of the BSP of a map of the Doom engine (DoomBspLeaf, a sub
sector) as a figure of the XY plane at a height of the map, from its boundary
(DoomBspLeafBoundary):

- its openings, the edges of its convex polygon on the partition lines of the
  nodes above it, where no wall is, as cyan dashes;
- its walls, its line segments from their start to their end vertex, in
  yellow, each one with a short mark from its middle into the leaf, which is
  at the right of the line segment.

A leaf alone has wide strokes, the number of each line segment inside it near
the line segment, in yellow, the node of each opening inside it near the
opening (`node 56`), in cyan, and its name (`s59`) at its center, in white.
Among the other leaves of a map (`alone` false) the strokes are thin, without
marks, and the name is written only when the leaf is wide enough on the
screen.

paintHud writes the boundary of a leaf alone in the upper left corner of the
view: its name and its sector, a row for each line segment (its vertices, its
line and the side of the line it runs along) and a row for each opening (its
node).

Every stroke is made of triangles of the plane z = height, as wide in pixels at
any distance as its constant says, and the openings go before the walls, so
that a backend that draws them without the depth test, in their order, puts
the walls over the openings. The backends that draw the lists are the
`DoomBspLeafRenderer`s of each adapter (`OpenGL4DoomBspLeafRenderer`...).

C++ port of Java's `vsdk.toolkit.render.doom.DoomBspLeafPainter`.
*/
class DoomBspLeafPainter {
public:
    /// The thickness of the walls, of the openings and of the marks of a leaf alone, in pixels
    static constexpr double WALL_WIDTH = 5.0;
    static constexpr double OPENING_WIDTH = 3.0;
    static constexpr double MARK_WIDTH = 3.0;
    /// The thickness of the strokes among the other leaves, in pixels
    static constexpr double THIN_WIDTH = 1.5;
    /// The length of the marks, in pixels, and the longest one, as a part of its line segment
    static constexpr double MARK_LENGTH = 12.0;
    static constexpr double MARK_PROPORTION = 0.4;
    /// The length of a dash of an opening and of the gap after it, in pixels
    static constexpr double DASH_LENGTH = 10.0;
    /// The most dashes of an opening: longer ones when it would have more
    static constexpr int MAXIMUM_DASHES = 256;
    static constexpr int FONT_SIZE = 20;
    /// The distance from a stroke to its number, in pixels
    static constexpr double LABEL_GAP = 8.0;
    /// The smallest side of the box of a leaf on the screen, in pixels, to write its name among the other leaves
    static constexpr double MINIMUM_NAMED_SIZE = 48.0;
    /// The corner of the table of the HUD, the height of its rows and the size of its letters, in pixels
    static constexpr int HUD_MARGIN = 24;
    static constexpr int HUD_TOP = 56;
    static constexpr int HUD_ROW_HEIGHT = 24;
    static constexpr int HUD_FONT_SIZE = 18;

private:
    DoomBspLeafPainter();

    static int countLineSegments(const DoomMap& map, int leafIndex);

    static bool isWideOnTheScreen(const DoomBspLeafBoundary& boundary,
                                  double height, Camera* camera);

    static void addLabel(Gizmo2DDrawList* out, const Vector2Dd& point,
                         double height, Camera* camera,
                         const java::String& text, const ColorRgb& color);

    static void addAll(Gizmo3DDrawList* out,
                       java::ArrayList<Vector3Dd>* triangles,
                       const ColorRgb& color);

    /**
    The dashes of an edge, from its start, each one as long as the gap after
    it
    */
    static void addDashes(java::ArrayList<Vector3Dd>* triangles,
                          const Vector2Dd& start, const Vector2Dd& end,
                          double height, double width,
                          const CameraRaySampler& view, double near);

    /**
    The mark of a line segment, from its middle into the leaf at its right
    */
    static void addMark(java::ArrayList<Vector3Dd>* triangles,
                        const Vector2Dd& start, const Vector2Dd& end,
                        double height, const CameraRaySampler& view,
                        double near);

    /**
    The unit vector at the right of the direction from one point to another,
    where the leaf of a line segment is
    */
    static Vector2Dd rightOf(const Vector2Dd& start, const Vector2Dd& end);

    static Vector2Dd startOf(const DoomMap& map, int lineSegment);

    static Vector2Dd endOf(const DoomMap& map, int lineSegment);

public:
    /**
    Adds the openings and then the walls of a leaf.
    @param out list that receives the triangles, in map units
    @param map the map of the leaf
    @param boundary the boundary of the leaf
    @param height the height of the plane of the figure, in map units
    @param camera the camera that shows the map, with its vectors updated
    @param alone whether the leaf is drawn alone, with wide strokes and marks,
    or among the other leaves
    */
    static void paintLeaf(Gizmo3DDrawList* out, const DoomMap& map,
                          const DoomBspLeafBoundary& boundary, double height,
                          const Camera* camera, bool alone);

    /**
    Adds the name of a leaf at its center, and for a leaf alone the numbers of
    its line segments and the nodes of its openings, or nothing for what is
    out of the view.
    @param out list that receives the labels, in pixels of the viewport from
    its upper left corner
    @param map the map of the leaf
    @param boundary the boundary of the leaf
    @param height the height of the plane of the figure, in map units
    @param camera the camera that shows the map, with its vectors updated
    @param alone whether the leaf is drawn alone, or among the other leaves,
    where only a wide one has its name
    */
    static void paintLabels(Gizmo2DDrawList* out, const DoomMap& map,
                            const DoomBspLeafBoundary& boundary, double height,
                            Camera* camera, bool alone);

    /**
    Writes the boundary of a leaf in the upper left corner of the view, a row
    under the other: the rows of getHudRows, the first one in white, those of
    its line segments in yellow and those of its openings in cyan.
    @param out list that receives the labels, in pixels of the viewport from
    its upper left corner
    */
    static void paintHud(Gizmo2DDrawList* out, const DoomMap& map,
                         const DoomBspLeafBoundary& boundary);

    /**
    As paintHud, with the row of a line segment of the leaf in white, as the
    first one, which the viewer of the line segments uses to point to the
    selected one
    @param selectedLineSegment the index of the line segment in
    DoomMap::getLineSegments(), or -1 for none
    */
    static void paintHud(Gizmo2DDrawList* out, const DoomMap& map,
                         const DoomBspLeafBoundary& boundary,
                         int selectedLineSegment);

    /**
    The rows of the table of a leaf: its name and its sector (`Sub sector s59,
    sector 29`), a row for each line segment (`seg 202: vertex 19 to 13,
    lineDef 50, back`), and a row for each opening (`opening: partition of
    node 56`, or `opening: box of the map`)
    */
    static java::ArrayList<java::String> getHudRows(
        const DoomMap& map, const DoomBspLeafBoundary& boundary);

    /**
    The height where the figure of a leaf is drawn: the floor of its sector,
    so that it is seen on the floor from the eyes of the player; 0 for a leaf
    without line segments
    */
    static double getFigureHeight(const DoomMap& map, int leaf);

    /**
    The name of a leaf, as the drawing of the tree shows it
    (DoomBspNodePainter::getChildName): `s` and its index
    */
    static java::String getName(int leaf);
};

#endif
