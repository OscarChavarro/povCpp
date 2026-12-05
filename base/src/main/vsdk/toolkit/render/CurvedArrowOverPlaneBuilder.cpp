#include <cmath>

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/render/CurvedArrowOverPlaneBuilder.h"

namespace {
const double MINIMUM_LENGTH = 1.0e-12;
}

CurvedArrowOverPlaneBuilder::CurvedArrowOverPlaneBuilder()
{
}

double CurvedArrowOverPlaneBuilder::curveFactor(double axisDistance,
    double fullLength, double curveOffsetPercent)
{
    double percent = axisDistance / fullLength;
    return curveOffsetPercent * fullLength * std::sin(percent * M_PI);
}

double CurvedArrowOverPlaneBuilder::curveSlope(double axisDistance,
    double fullLength, double curveOffsetPercent)
{
    double percent = axisDistance / fullLength;
    return curveOffsetPercent * M_PI * std::cos(percent * M_PI);
}

java::ArrayList<Vector3Dd> CurvedArrowOverPlaneBuilder::buildSegments(
    const Vector3Dd& startPoint, const Vector3Dd& endPoint,
    const Vector3Dd& planeNormal, double invert, double sizePercent,
    double curveOffsetPercent)
{
    java::ArrayList<Vector3Dd> segments;
    Vector3Dd axis = endPoint.subtract(startPoint);
    double fullLength = axis.length();

    if ( fullLength <= MINIMUM_LENGTH ) {
        return segments;
    }
    sizePercent = java::Math::min(1.0, java::Math::max(VSDK::EPSILON,
                                                       sizePercent));
    curveOffsetPercent = java::Math::min(1.0, java::Math::max(0.0,
                                                    curveOffsetPercent));

    double factor = fullLength * sizePercent;
    double delta = factor / SEGMENTS;
    Vector3Dd tangentAxis = axis.normalized();
    Vector3Dd curveAxis = tangentAxis.crossProduct(planeNormal);

    if ( curveAxis.length() <= MINIMUM_LENGTH ) {
        segments.add(startPoint);
        segments.add(endPoint);
        return segments;
    }
    curveAxis = curveAxis.normalized();

    for ( int i = 0; i < SEGMENTS; i++ ) {
        double t0 = i * delta;
        segments.add(point(startPoint, tangentAxis, curveAxis, invert, t0,
            fullLength, curveOffsetPercent));
        segments.add(point(startPoint, tangentAxis, curveAxis, invert,
            t0 + delta, fullLength, curveOffsetPercent));
    }

    //- Head ----------------------------------------------------------
    Vector3Dd tip = point(startPoint, tangentAxis, curveAxis, invert, factor,
        fullLength, curveOffsetPercent);
    Vector3Dd tangent = tangentAxis.add(curveAxis.multiply(invert *
        curveSlope(factor, fullLength, curveOffsetPercent)));
    if ( tangent.length() <= MINIMUM_LENGTH ) {
        tangent = tangentAxis;
    }
    tangent = tangent.normalized();

    Vector3Dd headSide = tangent.crossProduct(planeNormal);
    if ( headSide.length() <= MINIMUM_LENGTH ) {
        headSide = curveAxis;
    }
    headSide = headSide.normalized();

    double headLength = factor * 0.1;
    double headHalfWidth = fullLength * curveOffsetPercent * 0.5;
    Vector3Dd headBase = tip.subtract(tangent.multiply(headLength));

    segments.add(tip);
    segments.add(headBase.add(headSide.multiply(headHalfWidth)));
    segments.add(tip);
    segments.add(headBase.add(headSide.multiply(-headHalfWidth)));
    return segments;
}

Vector3Dd CurvedArrowOverPlaneBuilder::point(const Vector3Dd& startPoint,
    const Vector3Dd& tangentAxis, const Vector3Dd& curveAxis, double invert,
    double axisDistance, double fullLength, double curveOffsetPercent)
{
    return startPoint.add(tangentAxis.multiply(axisDistance).add(
        curveAxis.multiply(invert *
            curveFactor(axisDistance, fullLength, curveOffsetPercent))));
}
