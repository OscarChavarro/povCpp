#ifndef __POLYHEDRAL_BOUNDED_SOLID_DEBUG_HUD_PAINTER__
#define __POLYHEDRAL_BOUNDED_SOLID_DEBUG_HUD_PAINTER__

#include "vsdk/toolkit/common/color/ColorRgb.h"

class Camera;
class Gizmo2DDrawList;
class PolyhedralBoundedSolid;

/**
Labels of the debugger of `PolyhedralBoundedSolid`s over a viewport, as a
`Gizmo2DDrawList` that every adapter draws with its 2D draw list renderer:

- The id of the selected face, at the middle of its projection
  (`paintSelectedFaceLabel`).
- The ids of the vertices (`paintDebugVertexLabels`), grouping the ones
  that are close to each other in one label and leaving out the ones the
  solid hides (tested with a ray from the camera).
*/
class PolyhedralBoundedSolidDebugHUDPainter {
private:
    PolyhedralBoundedSolidDebugHUDPainter();

public:
    static const ColorRgb FACE_LABEL_COLOR;
    static const ColorRgb VERTEX_LABEL_COLOR;
    /// Distance, in pixels, from a vertex to its label, along x and y
    static const int VERTEX_LABEL_OFFSET = 4;
    /// Vertices whose projections are closer than this, in pixels, share a
    /// label
    static constexpr double VERTEX_LABEL_GROUPING_PIXELS = 18.0;

    /**
    Adds the label of a face: its id, in `FACE_LABEL_COLOR`, at the average
    of the projections of its vertices inside the view volume. Nothing is
    added for an index out of the faces of the solid, or a face with no
    vertex inside the view volume.
    @param out list receiving the label, in pixels of the viewport from its
    upper left corner
    @param solid solid the face belongs to
    @param faceIndex index of the face in the list of faces of the solid
    @param camera camera that views the solid
    @param viewportWidth width of the viewport, in pixels
    @param viewportHeight height of the viewport, in pixels
    @param fontSize size of the font of the label, in pixels
    */
    static void paintSelectedFaceLabel(
        Gizmo2DDrawList* out,
        PolyhedralBoundedSolid* solid,
        int faceIndex,
        Camera* camera,
        int viewportWidth,
        int viewportHeight,
        int fontSize);

    /**
    Adds the labels of the vertices of a solid, in `VERTEX_LABEL_COLOR`:
    the vertices that are close to each other (in space or in the viewport)
    share one label with their ids, `VERTEX_LABEL_OFFSET` pixels to the right
    and below the projection of the first one of them, and only the vertices
    not hidden by the solid are listed.
    @param out list receiving the labels, in pixels of the viewport from its
    upper left corner
    @param solid the solid
    @param camera camera that views the solid
    @param viewportWidth width of the viewport, in pixels
    @param viewportHeight height of the viewport, in pixels
    @param fontSize size of the font of the labels, in pixels
    */
    static void paintDebugVertexLabels(
        Gizmo2DDrawList* out,
        PolyhedralBoundedSolid* solid,
        Camera* camera,
        int viewportWidth,
        int viewportHeight,
        int fontSize);
};

#endif
