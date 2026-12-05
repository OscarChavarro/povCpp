#ifndef __PARAMETRIC_CURVE_PAINTER__
#define __PARAMETRIC_CURVE_PAINTER__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"

class GizmoPrimitiveSink;
class ParametricCurve;

/**
Line sets that present a `ParametricCurve`: each segment of the curve
(segments ending at a `BREAK` point are skipped, as the point after them) is
approximated by the polyline of `ParametricCurve::calculatePoints`.

- `paintPolylines`: the polylines (unlit, one color).
- `paintVertexCrosses`: the vertices of the polylines as small crosses
  along the three axes (the points of a curve).
- `paintControlPoints`: the control points of the curve as crosses on the
  xy plane, and the lines from each point to its tangent (Bezier and
  Hermite) points; `paintPointCrosses` the first point of each element of a
  list of control points.
- `calculateInteriorContours`: the closed contours that bound the interior
  of a planar curve (i.e. a glyph), split at each `BREAK`, for a polygon
  tessellator.

C++ counterpart of Java's `vsdk.toolkit.render.ParametricCurvePainter`.
C++ port note: Java's `curve.types`/`curve.points` are read through
`getPointSize`, `getPointType` and `getPointVector`, and a list of control
points (Java's `ArrayList<Vector3Dd[]>`) is a list of lists.
*/
class ParametricCurvePainter {
public:
    static constexpr double LINE_WIDTH = 1.0;
    static const ColorRgb VERTEX_CROSS_COLOR;
    /// Half size of the vertex crosses, relative to the size of the curve
    static constexpr double VERTEX_CROSS_SIZE_FACTOR = 0.01;
    static constexpr double VERTEX_CROSS_LINE_WIDTH = 2.0;
    /// Half size of the control point crosses
    static constexpr double CONTROL_POINT_HALF_SIZE = 0.02;
    static const ColorRgb CONTROL_LINE_COLOR;
    static const ColorRgb CONTROL_CENTER_POINT_COLOR;
    static const ColorRgb CONTROL_TANGENT_POINT_COLOR;

    /**
    @param curve a curve
    @return the polylines of its segments, in order (none if it has less
    than two points)
    */
    static java::ArrayList<java::ArrayList<Vector3Dd> > calculatePolylines(
        const ParametricCurve* curve);

    /**
    Adds the segments of the polylines of the curve.
    */
    static void paintPolylines(GizmoPrimitiveSink* out,
                               const ParametricCurve* curve,
                               const ColorRgb& color);

    /**
    Adds, for each vertex of the polylines, segments along x, y and z
    centered at it, of half size `VERTEX_CROSS_SIZE_FACTOR` times the largest
    side of the bounding box of the vertices.
    */
    static void paintVertexCrosses(GizmoPrimitiveSink* out,
                                   const ParametricCurve* curve);

    /**
    Adds an x shaped cross on the xy plane, of half size
    `CONTROL_POINT_HALF_SIZE`, centered at p: the segment from (+h, -h) to
    (-h, +h), then the one from (+h, +h) to (-h, -h).
    */
    static void paintCross(GizmoPrimitiveSink* out, const Vector3Dd& p,
                           const ColorRgb& color);

    /**
    Adds the mark of the first control point: the closed line through
    (-h, -h), (+h, -h), (-h, +h), (+h, +h) around p (an hourglass).
    */
    static void paintFirstPointMark(GizmoPrimitiveSink* out,
                                    const Vector3Dd& p,
                                    const ColorRgb& color);

    /**
    Adds a cross at the first point of each element of the list.
    */
    static void paintPointCrosses(
        GizmoPrimitiveSink* out,
        const java::ArrayList<java::ArrayList<Vector3Dd> >& points);

    /**
    Adds the control points of the curve: for each point, a cross at it and,
    for Bezier and Hermite points, crosses at its tangent points (the
    outgoing one for the first point, the incoming one for the last point,
    both otherwise) and lines from the point to them; then the mark of the
    first point (see `paintFirstPointMark`).
    */
    static void paintControlPoints(GizmoPrimitiveSink* out,
                                   const ParametricCurve* curve,
                                   const ColorRgb& lineColor,
                                   const ColorRgb& centerPointColor,
                                   const ColorRgb& tangentPointColor);

    /**
    @param curve a planar curve
    @return the contours of its interior: the vertices of its polylines, a
    new contour after each `BREAK`, skipping each vertex closer than
    `VSDK::EPSILON` to the previous one or to the first one of its contour
    (empty contours are not given)
    */
    static java::ArrayList<java::ArrayList<Vector3Dd> >
    calculateInteriorContours(const ParametricCurve* curve);

private:
    ParametricCurvePainter();

    static void paintElement(GizmoPrimitiveSink* out,
                             const java::ArrayList<Vector3Dd>& element,
                             const int* tangentPoints, int tangentCount,
                             const ColorRgb& lineColor,
                             const ColorRgb& centerPointColor,
                             const ColorRgb& tangentPointColor);
};

#endif
