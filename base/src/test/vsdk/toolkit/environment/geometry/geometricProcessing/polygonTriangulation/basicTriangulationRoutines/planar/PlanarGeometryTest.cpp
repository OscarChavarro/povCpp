// Checks the exact predicates and the constructions in cases that the example polygons do not reach.

#include <gtest/gtest.h>

#include "java/lang/Math.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarConstructions.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarPredicates.h"

static double above(double value)
{
    return java::Math::nextAfter(value, 1e300);
}

static double below(double value)
{
    return java::Math::nextAfter(value, -1e300);
}

TEST(PlanarGeometryTest, orientation)
{
    // 1. Arrange
    const Vector2Dd q(12.0, 12.0);
    const Vector2Dd r(24.0, 24.0);

    // Action
    const int orientation1 = _PlanarPredicates::orientation(Vector2Dd(0.5, 0.5), q, r);
    const int orientation2 = _PlanarPredicates::orientation(Vector2Dd(above(0.5), 0.5), q, r);
    const int orientation3 = _PlanarPredicates::orientation(Vector2Dd(0.5, above(0.5)), q, r);
    const int orientation4 = _PlanarPredicates::orientation(Vector2Dd(0.5, above(0.5)), r, q);
    const int orientation5 = _PlanarPredicates::orientation(Vector2Dd(0.0, 0.0), Vector2Dd(1e-200, 0.0),
        Vector2Dd(0.0, 1e-200));

    // Assert
    EXPECT_EQ(0, orientation1)
        << "orientation: collinear";
    EXPECT_EQ(-1, orientation2)
        << "orientation: right by 1 ulp";
    EXPECT_EQ(1, orientation3)
        << "orientation: left by 1 ulp";
    EXPECT_EQ(-1, orientation4)
        << "orientation: exchanged points";
    EXPECT_EQ(1, orientation5) << "orientation: underflow";
}

TEST(PlanarGeometryTest, circle)
{
    // 1. Arrange
    const Vector2Dd p(1.0, 0.0);
    const Vector2Dd q(0.0, 1.0);
    const Vector2Dd r(-1.0, 0.0);

    // Action
    const int sideOfOrientedCircle1 =
        _PlanarPredicates::sideOfOrientedCircle(p, q, r, Vector2Dd(0.0, -1.0));
    const int sideOfOrientedCircle2 =
        _PlanarPredicates::sideOfOrientedCircle(p, q, r, Vector2Dd(0.0, above(-1.0)));
    const int sideOfOrientedCircle3 =
        _PlanarPredicates::sideOfOrientedCircle(p, q, r, Vector2Dd(0.0, below(-1.0)));
    const int sideOfOrientedCircle4 =
        _PlanarPredicates::sideOfOrientedCircle(r, q, p, Vector2Dd(0.0, 0.0));

    // Assert
    EXPECT_EQ(0, sideOfOrientedCircle1)
        << "circle: cocircular";
    EXPECT_EQ(1, sideOfOrientedCircle2)
        << "circle: inside by 1 ulp";
    EXPECT_EQ(-1, sideOfOrientedCircle3)
        << "circle: outside by 1 ulp";
    EXPECT_EQ(-1, sideOfOrientedCircle4)
        << "circle: clockwise";
}

TEST(PlanarGeometryTest, otherPredicates)
{
    // 1. Arrange
    const Vector2Dd origin(0.0, 0.0);
    const Vector2Dd right(1.0, 0.0);
    const _PlanarTriangle triangle(origin, Vector2Dd(2.0, 0.0), Vector2Dd(0.0, 2.0));

    // Action
    const int angle1 = _PlanarPredicates::angle(right, origin, Vector2Dd(0.0, 1.0));
    const int angle2 = _PlanarPredicates::angle(right, origin, Vector2Dd(1e-300, 1.0));
    const int angle3 = _PlanarPredicates::angle(right, origin, Vector2Dd(-1e-300, 1.0));
    const int compareDistance1 =
        _PlanarPredicates::compareDistance(origin, Vector2Dd(3.0, 4.0), Vector2Dd(5.0, 0.0));
    const int compareDistance2 =
        _PlanarPredicates::compareDistance(origin, Vector2Dd(3.0, 4.0), Vector2Dd(above(5.0), 0.0));
    const int sideOfCircumcenter1 =
        _PlanarPredicates::sideOfCircumcenter(_PlanarSegment(origin, Vector2Dd(3.0, 3.0)), triangle);
    const int sideOfCircumcenter2 =
        _PlanarPredicates::sideOfCircumcenter(_PlanarSegment(origin, Vector2Dd(0.0, 1.0)), triangle);
    const int sideOfCircumcenter3 =
        _PlanarPredicates::sideOfCircumcenter(_PlanarSegment(Vector2Dd(0.0, 1.0), origin), triangle);

    // Assert
    EXPECT_EQ(0, angle1) << "angle: right";
    EXPECT_EQ(1, angle2) << "angle: acute";
    EXPECT_EQ(-1, angle3)
        << "angle: obtuse";

    EXPECT_EQ(0, compareDistance1)
        << "distance: equal";
    EXPECT_EQ(-1, compareDistance2)
        << "distance: closer by 1 ulp";
    EXPECT_EQ(0, sideOfCircumcenter1)
        << "circumcenter: on the line";
    EXPECT_EQ(-1, sideOfCircumcenter2)
        << "circumcenter: to the right";
    EXPECT_EQ(1, sideOfCircumcenter3)
        << "circumcenter: to the left";
}

static void checkCrossing(const _PlanarSegment& segment, const _PlanarSegment& other, const Vector2Dd& expected,
    const char* message)
{
    EXPECT_TRUE(_PlanarConstructions::closestToCrossing(segment, other) == expected) << message;
    EXPECT_TRUE(_PlanarConstructions::closestToCrossing(other, segment) == expected) << message;
    EXPECT_TRUE(_PlanarConstructions::closestToCrossing(
        _PlanarSegment(segment.target, segment.source), other) == expected) << message;
}

TEST(PlanarGeometryTest, crossing)
{
    // 1. Arrange
    Vector2Dd point(5.0, 5.0);

    // Action
    const bool intersects = _PlanarConstructions::intersect(_PlanarSegment(Vector2Dd(0.0, 0.0), Vector2Dd(1.0, 0.0)),
        _PlanarSegment(Vector2Dd(0.0, 1.0), Vector2Dd(1.0, 1.0)), point);

    // Action / Assert
    // CGAL 6.3-beta1 gives (7, 0) for this one.
    checkCrossing(_PlanarSegment(Vector2Dd(0.0, 0.0), Vector2Dd(4.0, 0.0)),
        _PlanarSegment(Vector2Dd(1.0, -1.0), Vector2Dd(1.0, 3.0)), Vector2Dd(1.0, 0.0), "crossing: exact");
    checkCrossing(_PlanarSegment(Vector2Dd(0.0, 0.0), Vector2Dd(1.0, 1.0)),
        _PlanarSegment(Vector2Dd(0.0, 1.0), Vector2Dd(1.0, -1.0)), Vector2Dd(1.0 / 3.0, 1.0 / 3.0),
        "crossing: rounded 1/3");
    checkCrossing(_PlanarSegment(Vector2Dd(0.0, 0.0), Vector2Dd(10.0, 10.0)),
        _PlanarSegment(Vector2Dd(0.0, 22.0), Vector2Dd(4.0, -2.0)), Vector2Dd(22.0 / 7.0, 22.0 / 7.0),
        "crossing: rounded 22/7");

    // Assert
    EXPECT_TRUE(!intersects && point == Vector2Dd(5.0, 5.0))
        << "intersection: parallel segments";
}
