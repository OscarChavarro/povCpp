#include <cmath>
#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/curve/ParametricCurve.h"

static const double EPSILON = 1.0e-12;

// Adds a point with its controls, the ones with x = NONE are not given
static const double NONE = 1.0e30;

static void addPoint(ParametricCurve &curve, int type,
    double x0, double y0, double x1 = NONE, double y1 = 0, double x2 = NONE, double y2 = 0) {
    java::ArrayList<Vector3Dd> point;

    point.add(Vector3Dd(x0, y0, 0));
    if ( x1 < NONE ) {
        point.add(Vector3Dd(x1, y1, 0));
    }
    if ( x2 < NONE ) {
        point.add(Vector3Dd(x2, y2, 0));
    }
    curve.addPoint(point, type);
}

static void addBreak(ParametricCurve &curve) {
    curve.addPoint(java::ArrayList<Vector3Dd>(), ParametricCurve::BREAK);
}

// From <0, 0> to <2, 0> with control point <1, 2>
static void addQuadratic(ParametricCurve &curve) {
    addPoint(curve, ParametricCurve::CORNER, 0, 0);
    addPoint(curve, ParametricCurve::QUAD, 2, 0, 1, 2);
}

static void expectPoint(const Vector3Dd &actual, double x, double y) {
    EXPECT_NEAR(x, actual.x(), EPSILON);
    EXPECT_NEAR(y, actual.y(), EPSILON);
    EXPECT_NEAR(0.0, actual.z(), EPSILON);
}

// (1-t)^2 p0 + 2t(1-t) p1 + t^2 p2
TEST(ParametricCurveTest, EvaluatesTheQuadraticBezierCurve) {
    // 1. Arrange
    const double expected[][3] = {
        {0, 0, 0}, {0.25, 0.5, 0.75}, {0.5, 1, 1}, {0.75, 1.5, 0.75}, {1, 2, 0}};
    ParametricCurve curve;
    addQuadratic(curve);

    for ( int i = 0; i < 5; i++ ) {
        Vector3Dd point;

        // Action
        const bool evaluated = curve.evaluate(1, expected[i][0], point);

        // Assert
        EXPECT_TRUE(evaluated);
        expectPoint(point, expected[i][1], expected[i][2]);
    }
}

TEST(ParametricCurveTest, EvaluatesBezierAndHermiteWithTheControlsOfBothEnds) {
    // 1. Arrange
    ParametricCurve bezier;
    ParametricCurve hermite;
    Vector3Dd bezierPoint;
    Vector3Dd hermitePoint;
    addPoint(bezier, ParametricCurve::BEZIER, 0, 0, -9, -9, 0, 2);
    addPoint(bezier, ParametricCurve::BEZIER, 3, 0, 3, 2, -9, -9);
    addPoint(hermite, ParametricCurve::HERMITE, 0, 0, -9, -9, 0, 6);
    addPoint(hermite, ParametricCurve::HERMITE, 3, 0, 0, -6, -9, -9);

    // Action
    bezier.evaluate(1, 0.5, bezierPoint);
    hermite.evaluate(1, 0.5, hermitePoint);

    // Assert
    expectPoint(bezierPoint, 1.5, 1.5);
    expectPoint(hermitePoint, 1.5, 1.5);
}

TEST(ParametricCurveTest, GoesForwardInTheSegmentsOfABspline) {
    // 1. Arrange
    const double controls[][2] = {{0, 0}, {1, 3}, {3, 3}, {4, 0}, {6, -1}, {8, 2}};
    ParametricCurve curve;
    Vector3Dd start;
    Vector3Dd end;
    Vector3Dd next;
    for ( int i = 0; i < 6; i++ ) {
        addPoint(curve, ParametricCurve::UNRBSPLINE, controls[i][0], controls[i][1]);
    }

    // Action
    curve.evaluate(3, 0, start);
    curve.evaluate(3, 1, end);
    curve.evaluate(4, 0, next);

    // Assert
    expectPoint(start, (0 + 4*1 + 3)/6.0, (0 + 4*3 + 3)/6.0);
    expectPoint(end, (1 + 4*3 + 4)/6.0, (3 + 4*3 + 0)/6.0);
    expectPoint(next, end.x(), end.y());
}

// The first segment after a break used to be drawn as a straight line
TEST(ParametricCurveTest, SamplesTheFirstSegmentAfterABreakAsACurve) {
    // 1. Arrange
    ParametricCurve curve;
    addQuadratic(curve);
    addBreak(curve);
    addPoint(curve, ParametricCurve::CORNER, 10, 0);
    addPoint(curve, ParametricCurve::QUAD, 12, 0, 11, 2);
    curve.setApproximationSteps(2);

    // Action
    const java::ArrayList<Vector3Dd> breakSegment = curve.calculatePoints(2, false);
    const java::ArrayList<Vector3Dd> startSegment = curve.calculatePoints(3, false);
    const java::ArrayList<Vector3Dd> polyline = curve.calculatePoints(4, false);

    // Assert
    EXPECT_EQ(2, curve.getNumPieces());
    EXPECT_EQ(0, (int)breakSegment.size());
    EXPECT_EQ(0, (int)startSegment.size());
    ASSERT_EQ(3, (int)polyline.size());
    expectPoint(polyline.get(1), 11, 1);
}

TEST(ParametricCurveTest, SamplesABsplineAfterABreakFromItsFourthPoint) {
    // 1. Arrange
    ParametricCurve curve;
    addQuadratic(curve);
    addBreak(curve);
    for ( int i = 0; i < 4; i++ ) {
        addPoint(curve, ParametricCurve::UNRBSPLINE, i, 5);
    }
    curve.setApproximationSteps(1);

    // Action
    const java::ArrayList<Vector3Dd> third = curve.calculatePoints(5, false);
    const java::ArrayList<Vector3Dd> fourth = curve.calculatePoints(6, false);

    // Assert
    EXPECT_EQ(0, (int)third.size());
    ASSERT_EQ(2, (int)fourth.size());
    expectPoint(fourth.get(0), 1, 5);
    expectPoint(fourth.get(1), 2, 5);
}

TEST(ParametricCurveTest, HasATightBoxWithNegativeCoordinates) {
    // 1. Arrange
    ParametricCurve curve;
    addPoint(curve, ParametricCurve::CORNER, -5, -6);
    addPoint(curve, ParametricCurve::CORNER, -1, -8);

    // Action
    double *minMax = curve.getMinMax();

    // Assert
    EXPECT_DOUBLE_EQ(-5.0, minMax[0]);
    EXPECT_DOUBLE_EQ(-8.0, minMax[1]);
    EXPECT_DOUBLE_EQ(-1.0, minMax[3]);
    EXPECT_DOUBLE_EQ(-6.0, minMax[4]);
    delete[] minMax;
}

// The inner points of a straight segment used to be outside
TEST(ParametricCurveTest, ItsSegmentsAreItsLimit) {
    // 1. Arrange
    const double cases[][3] = {
        {0, 0, 1}, {2, 0, 1}, {4, 0, 1}, {2, 0.05, 1}, {2, 0.2, 0}, {-0.2, 0, 0},
        {4.2, 0, 0}, {7, 0, 0}, {10, 3, 1}, {10, 6.2, 0}};
    ParametricCurve curve;
    addPoint(curve, ParametricCurve::CORNER, 0, 0);
    addPoint(curve, ParametricCurve::CORNER, 4, 0);
    addBreak(curve);
    addPoint(curve, ParametricCurve::CORNER, 10, 0);
    addPoint(curve, ParametricCurve::CORNER, 10, 6);

    for ( int i = 0; i < 10; i++ ) {
        // Action
        const int containment = curve.doContainmentTest(Vector3Dd(cases[i][0], cases[i][1], 0), 0.1);

        // Assert
        EXPECT_EQ(cases[i][2] > 0 ? (int)Geometry::LIMIT : (int)Geometry::OUTSIDE, containment);
    }
}
