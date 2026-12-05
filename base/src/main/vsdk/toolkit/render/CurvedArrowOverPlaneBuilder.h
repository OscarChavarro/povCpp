#ifndef __CURVED_ARROW_OVER_PLANE_BUILDER__
#define __CURVED_ARROW_OVER_PLANE_BUILDER__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"

/**
Builds the segments of an arrow that goes from a point towards another one,
curved over a plane (half a period of a sine, away from the straight line
between them), with a head of two segments at its tip. The debug
presentations of boundary representations draw the half edges of a loop
with them, so the side of the face they belong to is seen.
*/
class CurvedArrowOverPlaneBuilder {
private:
    CurvedArrowOverPlaneBuilder();

    static Vector3Dd point(const Vector3Dd& startPoint,
        const Vector3Dd& tangentAxis, const Vector3Dd& curveAxis,
        double invert, double axisDistance, double fullLength,
        double curveOffsetPercent);

public:
    /// Number of segments of the body of the arrow
    static const int SEGMENTS = 10;

    /**
    @return how far from the straight line the arrow is, at a distance along
    it
    */
    static double curveFactor(double axisDistance, double fullLength,
                              double curveOffsetPercent);

    /**
    @return the derivative of `curveFactor` along the straight line
    */
    static double curveSlope(double axisDistance, double fullLength,
                             double curveOffsetPercent);

    /**
    @param startPoint where the arrow starts
    @param endPoint where the straight line of the arrow would end
    @param planeNormal normal of the plane the arrow is curved over
    @param invert 1 or -1, side of the straight line the arrow is curved to
    @param sizePercent fraction of the straight line the arrow covers
    (clamped to (0, 1])
    @param curveOffsetPercent maximum distance of the arrow to the straight
    line, as a fraction of its length (clamped to [0, 1])
    @return the two ends of each segment of the arrow: the straight line
    when the plane does not define a side, nothing when the points are the
    same
    */
    static java::ArrayList<Vector3Dd> buildSegments(
        const Vector3Dd& startPoint, const Vector3Dd& endPoint,
        const Vector3Dd& planeNormal, double invert, double sizePercent,
        double curveOffsetPercent);
};

#endif
