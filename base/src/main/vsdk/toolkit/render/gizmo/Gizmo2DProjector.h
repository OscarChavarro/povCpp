#ifndef __GIZMO_2D_PROJECTOR__
#define __GIZMO_2D_PROJECTOR__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/common/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector4Dd.h"
#include "vsdk/toolkit/render/gizmo/GizmoPrimitiveSink.h"

class Camera;
class Gizmo2DDrawList;

/**
Geometric stage of the 2D gizmo pipeline [FOLE1992].6: takes the world space
primitives the 3D painters of the gizmos build (triangle strips, fans,
segments, see `GizmoPrimitiveSink`), transforms them with the projection
matrix of a camera, clips them in homogeneous coordinates (see
`HomogeneousClipper`) and maps the result to the pixels of the viewport of
the camera, adding them to a `Gizmo2DDrawList`.

Pixels have the origin at the upper left corner of the viewport and grow
downwards; the viewport size is the one of the camera (see
`Camera::updateViewportResize`).
*/
class Gizmo2DProjector : public GizmoPrimitiveSink {
private:
    Matrix4x4d projection;
    double width;
    double height;
    Gizmo2DDrawList* gizmo2DDrawList;

    double toPixelX(double ndcX) const;
    double toPixelY(double ndcY) const;

public:
    /**
    @param camera camera viewing the gizmo, with its viewport size updated
    @param gizmo2DDrawList list receiving the projected primitives
    */
    Gizmo2DProjector(const Camera* camera, Gizmo2DDrawList* gizmo2DDrawList);

    /**
    @param projection matrix that takes the primitives to clip space
    @param width width of the viewport, in pixels
    @param height height of the viewport, in pixels
    @param gizmo2DDrawList list receiving the projected primitives
    */
    Gizmo2DProjector(const Matrix4x4d& projection, double width,
                     double height, Gizmo2DDrawList* gizmo2DDrawList);

    virtual ~Gizmo2DProjector();

    Gizmo2DDrawList* getGizmo2DDrawList() const;

    //= Polygons ==========================================================

    /**
    Adds a simple polygon (convex or not), given by its vertices in order.
    */
    virtual void addPolygon(const java::ArrayList<Vector3Dd>& vertices,
                            const ColorRgb& color, double opacity) override;

    /**
    Adds a triangle strip, as one quad for each pair of consecutive edges (a
    strip of 4 vertices is one quad), which are drawn with fewer seams than
    its triangles.
    */
    virtual void addStrip(const java::ArrayList<Vector3Dd>& strip,
                          const ColorRgb& color, double opacity) override;

    /**
    Adds a triangle fan as its triangles (the first vertex is the center or
    apex of the fan).
    */
    virtual void addFanTriangles(const java::ArrayList<Vector3Dd>& fan,
                                 const ColorRgb& color,
                                 double opacity) override;

    /**
    Adds a planar triangle fan as one polygon (its center followed by its
    perimeter), so a translucent fan is not darker along its inner edges.
    */
    virtual void addFanAsPolygon(const java::ArrayList<Vector3Dd>& fan,
                                 const ColorRgb& color,
                                 double opacity) override;

    /**
    Adds a list of independent triangles (3 vertices each).
    */
    virtual void addTriangles(const java::ArrayList<Vector3Dd>& triangles,
                              const ColorRgb& color, double opacity) override;

    //= Lines and points ==================================================

    /**
    Adds a segment.
    @param depthBias added to its depth (negative is towards the viewer)
    */
    virtual void addSegment(const Vector3Dd& p0, const Vector3Dd& p1,
                            const ColorRgb& color, double lineWidth,
                            double depthBias) override;

    /**
    @param p point in world space
    @param outPixel its pixel (x, y) in the viewport (it may be outside the
    sides of the viewport)
    @return false if it is behind the camera or outside of the depth range
    of the view volume (the Java version returns null)
    */
    bool projectPoint(const Vector3Dd& p, double outPixel[2]) const;
};

#endif
