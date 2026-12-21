#ifndef __DOOM_MAP_VERTEX_PAINTER__
#define __DOOM_MAP_VERTEX_PAINTER__

#include "java/lang/String.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/render/gizmo/InputGizmo2DPainter.h"

class Camera;
class DoomMapVertexColumn;
class Gizmo2DDrawList;
class Gizmo3DDrawList;

/**
Presents a vertex of a map of the Doom engine, which is a column of vertices of its 3D model (DoomMapVertexColumn): a
red point at each height, the edges of a white box around them, from the lowest one to the highest one, and the index
of the vertex in white beside the highest one, over the scene. Seen from above it is a white square with a red point
at its center and its index.

The box is getBoxSize wide: BOX_SIZE map units, or more in an orthogonal view that shows the map so small that the
square would be lost. A vertex drawn alone is emphasized: its points, lines and text are larger.

The backends that draw the lists are the `DoomMapVertexRenderer`s of each adapter (`OpenGL4DoomMapVertexRenderer`...).

C++ port of Java's `vsdk.toolkit.render.doom.DoomMapVertexPainter`.
*/
class DoomMapVertexPainter {
public:
    /// The width of a box, in map units
    static constexpr double BOX_SIZE = 8.0;
    /// The least width of a box in an orthogonal view, in pixels
    static constexpr double MINIMUM_BOX_PIXELS = 10.0;
    static constexpr double POINT_SIZE = 4.0;
    static constexpr double EMPHASIZED_POINT_SIZE = 9.0;
    static constexpr double LINE_WIDTH = 1.0;
    static constexpr double EMPHASIZED_LINE_WIDTH = 2.0;
    static constexpr int FONT_SIZE = 11;
    static constexpr int EMPHASIZED_FONT_SIZE = 22;
    /// The distance from the box to its index, in pixels
    static constexpr double LABEL_GAP = 3.0;
    static constexpr int NOTE_FONT_SIZE = 16;
    /// The distance from a vertex to its note, in pixels
    static constexpr double NOTE_GAP = 8.0;

private:
    static constexpr double POINT_DEPTH_BIAS = -2.0e-4;
    static constexpr double LINE_DEPTH_BIAS = -1.0e-4;

    DoomMapVertexPainter();

public:
    /**
    The width of the boxes for a camera, in map units
    */
    static double getBoxSize(const Camera& camera);

    /**
    Adds the box of a column.
    @param out list that receives the edges, in map units
    @param boxSize the width of the box, in map units
    */
    static void paintBox(Gizmo3DDrawList* out,
                         const DoomMapVertexColumn& column, double boxSize,
                         bool emphasized);

    /**
    Adds the points of a column, one for each of its 3D vertices.
    @param out list that receives the points, in map units
    */
    static void paintPoints(Gizmo3DDrawList* out,
                            const DoomMapVertexColumn& column,
                            bool emphasized);

    /**
    Adds the index of a column beside its highest vertex, or nothing when that
    vertex is out of the view.
    @param out list that receives the label, in pixels of the viewport from
    its upper left corner
    @param camera the camera that shows the map, with its vectors updated
    @param boxSize the width of the box, in map units
    */
    static void paintLabel(Gizmo2DDrawList* out,
                           const DoomMapVertexColumn& column, Camera* camera,
                           double boxSize, bool emphasized);

    /**
    Adds a note about a vertex of the 3D model, centered over it (under it
    near the top of the view) and moved to be whole inside the view, or
    nothing when the vertex is out of the view.
    @param out list that receives the note, in pixels of the viewport from
    its upper left corner
    @param position where the vertex is, in map units
    @param camera the camera that shows the map, with its vectors updated
    @param measurer the measurer of the texts of the adapter
    */
    static void paintNote(Gizmo2DDrawList* out, const Vector3Dd& position,
                          const java::String& text, Camera* camera,
                          const InputGizmo2DPainter::TextMeasurer* measurer);
};

#endif
