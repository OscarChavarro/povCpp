#include <cmath>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/render/HomogeneousClipper.h"

namespace {
const int NUMBER_OF_CLIP_PLANES = 6;
/// Planes a, b, c, d of the view volume: a point is inside a plane when
/// a*x + b*y + c*z + d*w >= 0
const double CLIP_PLANES[NUMBER_OF_CLIP_PLANES][4] = {
    { 1.0, 0.0, 0.0, 1.0 },
    { -1.0, 0.0, 0.0, 1.0 },
    { 0.0, 1.0, 0.0, 1.0 },
    { 0.0, -1.0, 0.0, 1.0 },
    { 0.0, 0.0, 1.0, 1.0 },
    { 0.0, 0.0, -1.0, 1.0 }
};
}

HomogeneousClipper::HomogeneousClipper()
{
}

bool HomogeneousClipper::contains(const Vector4Dd& point)
{
    for ( int i = 0; i < NUMBER_OF_CLIP_PLANES; i++ ) {
        if ( evaluate(CLIP_PLANES[i], point) < 0.0 ) {
            return false;
        }
    }
    return true;
}

bool HomogeneousClipper::clipSegment(const Vector4Dd& start,
    const Vector4Dd& end, Vector4Dd& outStart, Vector4Dd& outEnd)
{
    Vector4Dd clippedStart = start;
    Vector4Dd clippedEnd = end;

    for ( int i = 0; i < NUMBER_OF_CLIP_PLANES; i++ ) {
        double d0 = evaluate(CLIP_PLANES[i], clippedStart);
        double d1 = evaluate(CLIP_PLANES[i], clippedEnd);

        if ( d0 < 0.0 && d1 < 0.0 ) {
            return false;
        }
        if ( d0 < 0.0 || d1 < 0.0 ) {
            double denominator = d0 - d1;
            if ( std::fabs(denominator) < VSDK::EPSILON ) {
                return false;
            }
            Vector4Dd intersection = interpolate(clippedStart, clippedEnd,
                d0 / denominator);
            if ( d0 < 0.0 ) {
                clippedStart = intersection;
            }
            else {
                clippedEnd = intersection;
            }
        }
    }
    outStart = clippedStart;
    outEnd = clippedEnd;
    return true;
}

java::ArrayList<Vector4Dd> HomogeneousClipper::clipPolygon(
    const java::ArrayList<Vector4Dd>& polygon)
{
    java::ArrayList<Vector4Dd> result = polygon;

    for ( int i = 0; i < NUMBER_OF_CLIP_PLANES; i++ ) {
        result = clipPolygonByPlane(result, CLIP_PLANES[i]);
        if ( result.size() < 3 ) {
            return java::ArrayList<Vector4Dd>();
        }
    }
    return result;
}

java::ArrayList<Vector4Dd> HomogeneousClipper::clipPolygonByPlane(
    const java::ArrayList<Vector4Dd>& polygon, const double plane[4])
{
    java::ArrayList<Vector4Dd> result;
    long n = polygon.size();

    result.ensureCapacity(n + 2);
    for ( long i = 0; i < n; i++ ) {
        const Vector4Dd& current = polygon.get(i);
        const Vector4Dd& next = polygon.get((i + 1) % n);
        double dc = evaluate(plane, current);
        double dn = evaluate(plane, next);

        if ( dc >= 0.0 ) {
            result.add(current);
        }
        if ( (dc >= 0.0) != (dn >= 0.0) ) {
            result.add(interpolate(current, next, dc / (dc - dn)));
        }
    }
    return result;
}

Vector4Dd HomogeneousClipper::interpolate(const Vector4Dd& a,
                                          const Vector4Dd& b, double t)
{
    return a.multiply(1.0 - t).add(b.multiply(t));
}

double HomogeneousClipper::evaluate(const double plane[4],
                                    const Vector4Dd& point)
{
    return plane[0] * point.x() + plane[1] * point.y() +
        plane[2] * point.z() + plane[3] * point.w();
}
