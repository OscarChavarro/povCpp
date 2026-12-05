#include "vsdk/toolkit/render/ParametricCurvePainter.h"

#include <limits>

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/geometry/curve/ParametricCurve.h"
#include "vsdk/toolkit/render/gizmo/GizmoPrimitiveSink.h"

constexpr double ParametricCurvePainter::LINE_WIDTH;
const ColorRgb ParametricCurvePainter::VERTEX_CROSS_COLOR(1, 0, 0);
constexpr double ParametricCurvePainter::VERTEX_CROSS_SIZE_FACTOR;
constexpr double ParametricCurvePainter::VERTEX_CROSS_LINE_WIDTH;
constexpr double ParametricCurvePainter::CONTROL_POINT_HALF_SIZE;
const ColorRgb ParametricCurvePainter::CONTROL_LINE_COLOR(1, 1, 0);
const ColorRgb ParametricCurvePainter::CONTROL_CENTER_POINT_COLOR(1, 0, 0);
const ColorRgb ParametricCurvePainter::CONTROL_TANGENT_POINT_COLOR(0, 1, 0);

java::ArrayList<java::ArrayList<Vector3Dd> >
ParametricCurvePainter::calculatePolylines(const ParametricCurve* curve)
{
    java::ArrayList<java::ArrayList<Vector3Dd> > polylines;

    if ( curve == nullptr ) {
        return polylines;
    }
    for ( int i = 1; i < curve->getPointSize(); i++ ) {
        if ( curve->getPointType(i) == ParametricCurve::BREAK ) {
            i++;
            continue;
        }
        polylines.add(curve->calculatePoints(i, false));
    }
    return polylines;
}

void ParametricCurvePainter::paintPolylines(GizmoPrimitiveSink* out,
    const ParametricCurve* curve, const ColorRgb& color)
{
    java::ArrayList<java::ArrayList<Vector3Dd> > polylines =
        calculatePolylines(curve);

    for ( long i = 0; i < polylines.size(); i++ ) {
        const java::ArrayList<Vector3Dd>& polyline = polylines.get(i);
        for ( long j = 0; j + 1 < polyline.size(); j++ ) {
            out->addSegment(polyline.get(j), polyline.get(j + 1), color,
                LINE_WIDTH, 0.0);
        }
    }
}

void ParametricCurvePainter::paintVertexCrosses(GizmoPrimitiveSink* out,
    const ParametricCurve* curve)
{
    java::ArrayList<java::ArrayList<Vector3Dd> > polylines =
        calculatePolylines(curve);
    java::ArrayList<Vector3Dd> vertices;

    for ( long i = 0; i < polylines.size(); i++ ) {
        vertices.addAll(polylines.get(i));
    }
    if ( vertices.isEmpty() ) {
        return;
    }
    double minmax[6] = {
        std::numeric_limits<double>::max(),
        std::numeric_limits<double>::max(),
        std::numeric_limits<double>::max(),
        -std::numeric_limits<double>::max(),
        -std::numeric_limits<double>::max(),
        -std::numeric_limits<double>::max()
    };
    for ( long i = 0; i < vertices.size(); i++ ) {
        const Vector3Dd& v = vertices.get(i);
        minmax[0] = java::Math::min(minmax[0], v.x());
        minmax[1] = java::Math::min(minmax[1], v.y());
        minmax[2] = java::Math::min(minmax[2], v.z());
        minmax[3] = java::Math::max(minmax[3], v.x());
        minmax[4] = java::Math::max(minmax[4], v.y());
        minmax[5] = java::Math::max(minmax[5], v.z());
    }
    double size = java::Math::max(minmax[3] - minmax[0],
        java::Math::max(minmax[4] - minmax[1], minmax[5] - minmax[2]));
    double h = java::Math::max(size, 1e-6) * VERTEX_CROSS_SIZE_FACTOR;
    const Vector3Dd axes[3] = {
        Vector3Dd(h, 0, 0), Vector3Dd(0, h, 0), Vector3Dd(0, 0, h)
    };

    for ( long i = 0; i < vertices.size(); i++ ) {
        const Vector3Dd& v = vertices.get(i);
        for ( int a = 0; a < 3; a++ ) {
            out->addSegment(v.subtract(axes[a]), v.add(axes[a]),
                VERTEX_CROSS_COLOR, VERTEX_CROSS_LINE_WIDTH, 0.0);
        }
    }
}

void ParametricCurvePainter::paintCross(GizmoPrimitiveSink* out,
    const Vector3Dd& p, const ColorRgb& color)
{
    double h = CONTROL_POINT_HALF_SIZE;
    out->addSegment(Vector3Dd(p.x() + h, p.y() - h, p.z()),
        Vector3Dd(p.x() - h, p.y() + h, p.z()), color, LINE_WIDTH, 0.0);
    out->addSegment(Vector3Dd(p.x() + h, p.y() + h, p.z()),
        Vector3Dd(p.x() - h, p.y() - h, p.z()), color, LINE_WIDTH, 0.0);
}

void ParametricCurvePainter::paintFirstPointMark(GizmoPrimitiveSink* out,
    const Vector3Dd& p, const ColorRgb& color)
{
    double h = CONTROL_POINT_HALF_SIZE;
    const Vector3Dd strip[5] = {
        Vector3Dd(p.x() - h, p.y() - h, p.z()),
        Vector3Dd(p.x() + h, p.y() - h, p.z()),
        Vector3Dd(p.x() - h, p.y() + h, p.z()),
        Vector3Dd(p.x() + h, p.y() + h, p.z()),
        Vector3Dd(p.x() - h, p.y() - h, p.z())
    };
    for ( int i = 0; i + 1 < 5; i++ ) {
        out->addSegment(strip[i], strip[i + 1], color, LINE_WIDTH, 0.0);
    }
}

void ParametricCurvePainter::paintPointCrosses(GizmoPrimitiveSink* out,
    const java::ArrayList<java::ArrayList<Vector3Dd> >& points)
{
    for ( long i = 0; i < points.size(); i++ ) {
        paintCross(out, points.get(i).get(0), CONTROL_CENTER_POINT_COLOR);
    }
}

/**
Adds a cross at the center point of an element and, for each tangent
point given, a cross at it and the line from the center point to it.
*/
void ParametricCurvePainter::paintElement(GizmoPrimitiveSink* out,
    const java::ArrayList<Vector3Dd>& element, const int* tangentPoints,
    int tangentCount, const ColorRgb& lineColor,
    const ColorRgb& centerPointColor, const ColorRgb& tangentPointColor)
{
    paintCross(out, element.get(0), centerPointColor);
    for ( int k = 0; k < tangentCount; k++ ) {
        int t = tangentPoints[k];
        paintCross(out, element.get(t), tangentPointColor);
        out->addSegment(element.get(0), element.get(t), lineColor,
            LINE_WIDTH, 0.0);
    }
}

void ParametricCurvePainter::paintControlPoints(GizmoPrimitiveSink* out,
    const ParametricCurve* curve, const ColorRgb& lineColor,
    const ColorRgb& centerPointColor, const ColorRgb& tangentPointColor)
{
    if ( curve == nullptr || curve->getPointSize() == 0 ) {
        return;
    }
    int last = curve->getPointSize() - 1;

    for ( int i = 0; i <= last; i++ ) {
        int type = curve->getPointType(i);
        const java::ArrayList<Vector3Dd>& element = curve->getPointVector(i);

        if ( type == ParametricCurve::BEZIER ||
             type == ParametricCurve::HERMITE ) {
            static const int FIRST[1] = { 2 };
            static const int LAST[1] = { 1 };
            static const int BOTH[2] = { 1, 2 };
            if ( i == 0 ) {
                paintElement(out, element, FIRST, 1, lineColor,
                    centerPointColor, tangentPointColor);
            }
            else if ( i == last ) {
                paintElement(out, element, LAST, 1, lineColor,
                    centerPointColor, tangentPointColor);
            }
            else {
                paintElement(out, element, BOTH, 2, lineColor,
                    centerPointColor, tangentPointColor);
            }
        }
        else {
            paintCross(out, element.get(0), centerPointColor);
        }
        if ( i == 0 ) {
            paintFirstPointMark(out, element.get(0), centerPointColor);
        }
    }
}

java::ArrayList<java::ArrayList<Vector3Dd> >
ParametricCurvePainter::calculateInteriorContours(
    const ParametricCurve* curve)
{
    java::ArrayList<java::ArrayList<Vector3Dd> > contours;
    java::ArrayList<Vector3Dd> contour;

    if ( curve == nullptr ) {
        return contours;
    }
    for ( int i = 1; i < curve->getPointSize(); i++ ) {
        if ( curve->getPointType(i) == ParametricCurve::BREAK ) {
            i++;
            if ( !contour.isEmpty() ) {
                contours.add(contour);
            }
            contour = java::ArrayList<Vector3Dd>();
            continue;
        }
        java::ArrayList<Vector3Dd> polyline = curve->calculatePoints(i, false);

        for ( long k = 0; k < polyline.size(); k++ ) {
            const Vector3Dd& v = polyline.get(k);
            if ( contour.isEmpty() ) {
                contour.add(v);
            }
            else if ( Vector3Dd::distance(v, contour.get(contour.size() - 1)) >
                          VSDK::EPSILON &&
                      Vector3Dd::distance(v, contour.get(0)) > VSDK::EPSILON ) {
                contour.add(v);
            }
        }
    }
    if ( !contour.isEmpty() ) {
        contours.add(contour);
    }
    return contours;
}
