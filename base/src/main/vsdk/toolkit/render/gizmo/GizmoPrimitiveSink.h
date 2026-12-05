#ifndef __GIZMO_PRIMITIVE_SINK__
#define __GIZMO_PRIMITIVE_SINK__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"

/**
Receiver of the world space primitives that the 3D painters of the gizmos
(`TranslateGizmo3DPainter`, `RotateGizmo3DPainter`...) build. The same
painter feeds every presentation of a gizmo:

- `Gizmo3DDrawList` keeps them for the OpenGL and WebGL renderers, which
  draw them with the depth test (the opaque ones first, then the translucent
  ones).
- `Gizmo2DProjector` projects them to the pixels of a viewport, as the flat
  polygons and lines of a `Gizmo2DDrawList`, for the 2D presentations (AWT,
  Xlib, HTML canvas, frame buffers).

A primitive is translucent when its opacity is less than 1.
*/
class GizmoPrimitiveSink {
public:
    virtual ~GizmoPrimitiveSink() {}

    /**
    Adds a planar polygon, given by its vertices in order. The 3D
    presentations need it convex; the 2D ones accept any simple polygon.
    */
    virtual void addPolygon(const java::ArrayList<Vector3Dd>& vertices,
                            const ColorRgb& color, double opacity) = 0;

    /**
    Adds a triangle strip.
    */
    virtual void addStrip(const java::ArrayList<Vector3Dd>& strip,
                          const ColorRgb& color, double opacity) = 0;

    /**
    Adds a triangle fan (the first vertex is the center or apex of the fan),
    not necessarily planar.
    */
    virtual void addFanTriangles(const java::ArrayList<Vector3Dd>& fan,
                                 const ColorRgb& color, double opacity) = 0;

    /**
    Adds a planar triangle fan, that the 2D presentations fill as one
    polygon (its center followed by its perimeter), so a translucent fan is
    not darker along its inner edges. Fans of less than 3 vertices are
    ignored.
    */
    virtual void addFanAsPolygon(const java::ArrayList<Vector3Dd>& fan,
                                 const ColorRgb& color, double opacity) = 0;

    /**
    Adds a list of independent triangles (3 vertices each).
    */
    virtual void addTriangles(const java::ArrayList<Vector3Dd>& triangles,
                              const ColorRgb& color, double opacity) = 0;

    /**
    Adds a segment.
    @param lineWidth width, in pixels
    @param depthBias added to its depth, in normalized device coordinates
    (negative is towards the viewer)
    */
    virtual void addSegment(const Vector3Dd& p0, const Vector3Dd& p1,
                            const ColorRgb& color, double lineWidth,
                            double depthBias) = 0;
};

#endif
