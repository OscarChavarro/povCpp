//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

#ifndef __POLYHEDRAL_BOUNDED_SOLID_DEBUG_PAINTER__
#define __POLYHEDRAL_BOUNDED_SOLID_DEBUG_PAINTER__

#include "vsdk/toolkit/common/color/ColorRgb.h"

class Camera;
class Gizmo3DDrawList;
class PolyhedralBoundedSolid;
class RendererConfiguration;
class _PolyhedralBoundedSolidFace;
class _PolyhedralBoundedSolidHalfEdge;

/**
Line and point presentations of a `PolyhedralBoundedSolid` used to inspect
and debug it, shared by every adapter that draws them (they only walk the
`Gizmo3DDrawList` built here), in the space of the solid:

- `paintEdges`: its edges, in their debug color, `EDGE_LINE_WIDTH` pixels
  wide (`MARKED_EDGE_LINE_WIDTH` when the debug color is not white).
- `paintVertices`: its vertices, in their debug color, of
  `VERTEX_POINT_SIZE` pixels (`MARKED_VERTEX_POINT_SIZE` when the debug
  color is not red).
- `paintVertexNormals`: at each vertex of each face, a segment along the
  normal of the face, from `NORMAL_LINE_LENGTH / 100` to
  `NORMAL_LINE_LENGTH`, in `NORMAL_COLOR`.
- `paintDegenerateFaces`: the boundary of the faces that are not a valid
  planar surface (see `_PolyhedralBoundedSolidFaceValidator`), drawn
  instead of their surface, `DEGENERATE_FACE_LINE_WIDTH` pixels wide in
  `DEGENERATE_FACE_COLOR`.
- `paintFaceBoundaries`: the half edges of the loops of a face (or of all
  of them) as arrows curved over the plane of the face (see
  `CurvedArrowOverPlaneBuilder`), counterclockwise for the outer loop and
  clockwise for the holes, in the color of the face (`colorForFaceIndex`).
- `paintEdgeVisibility`: the edges classified as seen from a camera
  (hidden, contour or visible) and, for one edge, the normals of its faces
  and samples of its quantitative invisibility.
- `paint`: the overlays a `RendererConfiguration` asks for over the
  surfaces (edges, vertices, normals, bounding volume and selection
  corners) and the degenerate faces, always.

Wires are pushed towards the viewer by `WIREFRAME_DEPTH_BIAS`, the points by
`POINTS_DEPTH_BIAS`, and the other marks by `HIGHLIGHT_DEPTH_BIAS`.

C++ counterpart of Java's `vsdk.toolkit.render.PolyhedralBoundedSolidDebugPainter`.
*/
class PolyhedralBoundedSolidDebugPainter {
public:
    static constexpr double WIREFRAME_DEPTH_BIAS = -1.0e-4;
    static constexpr double POINTS_DEPTH_BIAS = -2.0e-4;
    static constexpr double HIGHLIGHT_DEPTH_BIAS = -3.0e-4;
    static constexpr double EDGE_LINE_WIDTH = 1.0;
    static constexpr double MARKED_EDGE_LINE_WIDTH = 6.0;
    static constexpr double VERTEX_POINT_SIZE = 5.0;
    static constexpr double MARKED_VERTEX_POINT_SIZE = 15.0;
    static constexpr double NORMAL_LINE_LENGTH = 0.2;
    static const ColorRgb NORMAL_COLOR;
    static constexpr double DEGENERATE_FACE_LINE_WIDTH = 5.0;
    static const ColorRgb DEGENERATE_FACE_COLOR;
    static constexpr double SELECTED_FACE_LINE_WIDTH = 2.0;
    static constexpr double FACE_LINE_WIDTH = 1.0;
    static constexpr double EDGE_ARROW_SIZE = 0.5;
    static constexpr double EDGE_ARROW_CURVE_OFFSET = 0.1;
    static const ColorRgb HIDDEN_EDGE_COLOR;
    static constexpr double HIDDEN_EDGE_LINE_WIDTH = 1.0;
    static const ColorRgb CONTOUR_EDGE_COLOR;
    static constexpr double CONTOUR_EDGE_LINE_WIDTH = 4.0;
    static const ColorRgb VISIBLE_EDGE_COLOR;
    static constexpr double VISIBLE_EDGE_LINE_WIDTH = 2.0;
    /// Length of the normals of the two faces of an edge, at its middle
    static constexpr double EDGE_FACE_NORMAL_LENGTH = 0.1;
    static const ColorRgb EDGE_FACE1_NORMAL_COLOR;
    static const ColorRgb EDGE_FACE2_NORMAL_COLOR;
    /// Samples of the quantitative invisibility along an edge
    static constexpr int EDGE_SAMPLES = 20;
    static const ColorRgb VISIBLE_SAMPLE_COLOR;
    static constexpr double VISIBLE_SAMPLE_SIZE = 4.0;
    static const ColorRgb HIDDEN_SAMPLE_COLOR;
    static constexpr double HIDDEN_SAMPLE_SIZE = 2.0;

    /**
    Adds the overlays asked for by a configuration, in this order: edges
    (wires), vertices (points), normals, bounding volume (in its configured
    color), selection corners, and the degenerate faces (always).
    @param out list receiving the primitives
    @param solid the solid
    @param quality the configuration
    */
    static void paint(Gizmo3DDrawList* out, PolyhedralBoundedSolid* solid,
                      const RendererConfiguration* quality);

    /**
    Adds the edges of the solid with both half edges, in their debug color.
    */
    static void paintEdges(Gizmo3DDrawList* out,
                           PolyhedralBoundedSolid* solid);

    /**
    Adds the vertices of the solid, in their debug color.
    */
    static void paintVertices(Gizmo3DDrawList* out,
                              PolyhedralBoundedSolid* solid);

    /**
    Adds, for each vertex of each face with a containing plane, the normal
    of the face.
    */
    static void paintVertexNormals(Gizmo3DDrawList* out,
                                   PolyhedralBoundedSolid* solid);

    /**
    @param face a face
    @return true if the face is drawn as its boundary instead of its surface
    (see `_PolyhedralBoundedSolidFaceValidator::isSurfaceDegenerate`)
    */
    static bool isDrawnAsBoundaryOnly(_PolyhedralBoundedSolidFace* face);

    /**
    Adds the boundary of the faces drawn as boundary only (see
    `isDrawnAsBoundaryOnly`).
    */
    static void paintDegenerateFaces(Gizmo3DDrawList* out,
                                     PolyhedralBoundedSolid* solid);

    /**
    Adds the segments of the loops of a face, as the boundary of a face
    drawn as boundary only.
    */
    static void paintFaceBoundary(Gizmo3DDrawList* out,
                                  _PolyhedralBoundedSolidFace* face);

    /**
    @param index index of a face in the solid
    @return the color of its boundary in `paintFaceBoundaries`, one of 8
    */
    static ColorRgb colorForFaceIndex(int index);

    /**
    Adds the half edges of the faces as curved arrows.
    @param out list receiving the segments
    @param solid the solid
    @param faceIndex index of the only face to add (`SELECTED_FACE_LINE_WIDTH`
    pixels wide), or -1 for all of them (`FACE_LINE_WIDTH` pixels wide);
    nothing is added for less than -1
    */
    static void paintFaceBoundaries(Gizmo3DDrawList* out,
                                    PolyhedralBoundedSolid* solid,
                                    int faceIndex);

    /**
    Adds the edges classified as seen from a camera: hidden (both faces
    away from the camera) in `HIDDEN_EDGE_COLOR`, contour (one face away) in
    `CONTOUR_EDGE_COLOR` and visible in `VISIBLE_EDGE_COLOR` (also when
    there is no camera). For one edge seen from a camera, also the normals of
    its two faces at its middle and, if it is not hidden, `EDGE_SAMPLES`
    samples along it, `VISIBLE_SAMPLE_COLOR` where its quantitative
    invisibility is 0 and `HIDDEN_SAMPLE_COLOR` elsewhere.
    @param out list receiving the primitives
    @param solid the solid
    @param camera the camera, or null
    @param edgeIndex index of the only edge to add, or -1 for all of them;
    nothing is added for less than -1
    */
    static void paintEdgeVisibility(Gizmo3DDrawList* out,
                                    PolyhedralBoundedSolid* solid,
                                    const Camera* camera, int edgeIndex);

private:
    PolyhedralBoundedSolidDebugPainter();

    static void addHalfEdgeArrow(Gizmo3DDrawList* out,
                                 _PolyhedralBoundedSolidHalfEdge* he,
                                 _PolyhedralBoundedSolidHalfEdge* next,
                                 double invert, const ColorRgb& color,
                                 double width);
};

#endif
