#ifndef __HOMOGENEOUS_CLIPPER__
#define __HOMOGENEOUS_CLIPPER__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector4Dd.h"

/**
Clipping stage of the viewing pipeline [FOLE1992].6.5: clips points,
segments and polygons given in homogeneous clip coordinates (the result of
the projection matrix of a camera, see `Camera::calculateProjectionMatrix`)
against the six planes `-w <= x, y, z <= w` of the canonical view volume.

Clipping before the perspective division works the same for perspective and
orthogonal cameras, and keeps the parts of a primitive that are behind the
viewer out of the image. Every presentation of 3D primitives over a plane
shares it: the OpenGL line renderers (wide lines), the projection of the 2D
gizmos (`Gizmo2DProjector`) and the line drawings (`ClipSpaceLineProjector`,
`HiddenLineRenderer`).
*/
class HomogeneousClipper {
private:
    HomogeneousClipper();

    static java::ArrayList<Vector4Dd> clipPolygonByPlane(
        const java::ArrayList<Vector4Dd>& polygon, const double plane[4]);
    static Vector4Dd interpolate(const Vector4Dd& a, const Vector4Dd& b,
                                 double t);
    static double evaluate(const double plane[4], const Vector4Dd& point);

public:
    /**
    @param point point in clip coordinates
    @return true if the point is inside (or over the border of) the view
    volume
    */
    static bool contains(const Vector4Dd& point);

    /**
    Clips a segment, one plane after the other (the parametric clipping of
    Cyrus-Beck reduced to the planes of the canonical volume).
    @param start first end point, in clip coordinates
    @param end second end point, in clip coordinates
    @param outStart first end point of the part of the segment inside the
    view volume
    @param outEnd second end point of that part
    @return false if no part of the segment is inside (the Java version
    returns null)
    */
    static bool clipSegment(const Vector4Dd& start, const Vector4Dd& end,
                            Vector4Dd& outStart, Vector4Dd& outEnd);

    /**
    Clips a simple polygon (convex or not) with the algorithm of
    Sutherland-Hodgman.
    @param polygon vertices, in order, in clip coordinates
    @return the vertices of the part of the polygon inside the view volume,
    empty if it has less than 3 vertices
    */
    static java::ArrayList<Vector4Dd> clipPolygon(
        const java::ArrayList<Vector4Dd>& polygon);
};

#endif
