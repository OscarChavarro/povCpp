#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/curve/ParametricCurve.h"
#include "vsdk/toolkit/render/ParametricCurvePainter.h"
#include "vsdk/toolkit/render/gizmo/Gizmo3DDrawList.h"

/*
C++ counterpart of Java's `ParametricCurvePainterTest`. Java's null point of
a `BREAK` is an empty list.
*/
namespace {

const double EPS = 1.0e-9;

java::ArrayList<Vector3Dd> at(double x, double y)
{
    java::ArrayList<Vector3Dd> point;
    point.add(Vector3Dd(x, y, 0));
    return point;
}

java::ArrayList<Vector3Dd> element(const Vector3Dd& a, const Vector3Dd& b,
                                   const Vector3Dd& c)
{
    java::ArrayList<Vector3Dd> point;
    point.add(a);
    point.add(b);
    point.add(c);
    return point;
}

int countSegments(const Gizmo3DDrawList& list)
{
    int count = 0;
    const java::ArrayList<Gizmo3DDrawList::Primitive>& primitives =
        list.getPrimitives();
    for ( long i = 0; i < primitives.size(); i++ ) {
        EXPECT_TRUE(primitives.get(i).getKind() ==
            Gizmo3DDrawList::Kind::LINES);
        count += primitives.get(i).getNumberOfVertices() / 2;
    }
    return count;
}

/** Two pieces of corners: (0, 0)-(4, 0), then (10, 0)-(10, 6) */
void twoPieces(ParametricCurve& curve)
{
    curve.addPoint(at(0, 0), ParametricCurve::CORNER);
    curve.addPoint(at(4, 0), ParametricCurve::CORNER);
    curve.addPoint(java::ArrayList<Vector3Dd>(), ParametricCurve::BREAK);
    curve.addPoint(at(10, 0), ParametricCurve::CORNER);
    curve.addPoint(at(10, 6), ParametricCurve::CORNER);
}

}

TEST(ParametricCurvePainterTest, given_curveWithABreak_when_polylinesCalculated_then_onePerSegmentSkippingTheBreak)
{
    // 1. Arrange
    ParametricCurve curve;
    twoPieces(curve);

    // Action
    java::ArrayList<java::ArrayList<Vector3Dd> > polylines =
        ParametricCurvePainter::calculatePolylines(&curve);

    // Assert
    ASSERT_EQ(polylines.size(), 2);
    EXPECT_NEAR(polylines.get(0).get(1).x(), 4, EPS);
    EXPECT_NEAR(polylines.get(1).get(0).x(), 10, EPS);
    EXPECT_NEAR(polylines.get(1).get(1).y(), 6, EPS);
}

TEST(ParametricCurvePainterTest, given_curve_when_polylinesPainted_then_segmentsInTheColor)
{
    // 1. Arrange
    ParametricCurve curve;
    twoPieces(curve);
    Gizmo3DDrawList list;
    ColorRgb color(0.25, 0.5, 0.75);

    // Action
    ParametricCurvePainter::paintPolylines(&list, &curve, color);

    // Assert
    EXPECT_EQ(countSegments(list), 2);
    EXPECT_EQ(list.getPrimitives().get(0).getColor(0).distance(color), 0.0);
}

TEST(ParametricCurvePainterTest, given_curve_when_vertexCrossesPainted_then_threeSegmentsPerVertex)
{
    // 1. Arrange
    ParametricCurve curve;
    twoPieces(curve);
    Gizmo3DDrawList list;

    // Action
    ParametricCurvePainter::paintVertexCrosses(&list, &curve);

    // Assert
    EXPECT_EQ(countSegments(list), 4 * 3);
    const Gizmo3DDrawList::Primitive& p = list.getPrimitives().get(0);
    double h = 10 * ParametricCurvePainter::VERTEX_CROSS_SIZE_FACTOR;
    EXPECT_NEAR(p.getVertex(0).x(), -h, EPS);
    EXPECT_NEAR(p.getVertex(1).x(), h, EPS);
    EXPECT_EQ(p.getLineWidth(), ParametricCurvePainter::VERTEX_CROSS_LINE_WIDTH);
}

TEST(ParametricCurvePainterTest, given_cornerCurve_when_controlPointsPainted_then_crossesAndFirstPointMark)
{
    // 1. Arrange
    ParametricCurve curve;
    curve.addPoint(at(0, 0), ParametricCurve::CORNER);
    curve.addPoint(at(1, 0), ParametricCurve::CORNER);
    curve.addPoint(at(1, 1), ParametricCurve::CORNER);
    Gizmo3DDrawList list;

    // Action
    ParametricCurvePainter::paintControlPoints(&list, &curve,
        ParametricCurvePainter::CONTROL_LINE_COLOR,
        ParametricCurvePainter::CONTROL_CENTER_POINT_COLOR,
        ParametricCurvePainter::CONTROL_TANGENT_POINT_COLOR);

    // Assert
    // Three crosses of two segments, and the mark of four segments
    EXPECT_EQ(countSegments(list), 3 * 2 + 4);
}

TEST(ParametricCurvePainterTest, given_bezierCurve_when_controlPointsPainted_then_tangentPointsAndLines)
{
    // 1. Arrange
    ParametricCurve curve;
    curve.addPoint(element(Vector3Dd(0, 0, 0), Vector3Dd(-1, 0, 0),
        Vector3Dd(1, 1, 0)), ParametricCurve::BEZIER);
    curve.addPoint(element(Vector3Dd(4, 0, 0), Vector3Dd(3, 1, 0),
        Vector3Dd(5, 0, 0)), ParametricCurve::BEZIER);
    Gizmo3DDrawList list;

    // Action
    ParametricCurvePainter::paintControlPoints(&list, &curve,
        ParametricCurvePainter::CONTROL_LINE_COLOR,
        ParametricCurvePainter::CONTROL_CENTER_POINT_COLOR,
        ParametricCurvePainter::CONTROL_TANGENT_POINT_COLOR);

    // Assert
    // Per point: two crosses and a line; and the first point mark
    EXPECT_EQ(countSegments(list), 2 * 5 + 4);
    // After the cross of the first point (vertices 0 to 3), the cross of
    // its outgoing tangent point
    const Gizmo3DDrawList::Primitive& lines = list.getPrimitives().get(0);
    EXPECT_EQ(lines.getColor(4).distance(
        ParametricCurvePainter::CONTROL_TANGENT_POINT_COLOR), 0.0);
    EXPECT_NEAR(lines.getVertex(4).x(),
        1 + ParametricCurvePainter::CONTROL_POINT_HALF_SIZE, EPS);
}

TEST(ParametricCurvePainterTest, given_closedPiecesWithABreak_when_interiorContoursCalculated_then_repeatedVerticesSkipped)
{
    // 1. Arrange
    ParametricCurve curve;
    curve.addPoint(at(0, 0), ParametricCurve::CORNER);
    curve.addPoint(at(4, 0), ParametricCurve::CORNER);
    curve.addPoint(at(4, 3), ParametricCurve::CORNER);
    curve.addPoint(at(0, 0), ParametricCurve::CORNER);
    curve.addPoint(java::ArrayList<Vector3Dd>(), ParametricCurve::BREAK);
    curve.addPoint(at(1, 1), ParametricCurve::CORNER);
    curve.addPoint(at(2, 1), ParametricCurve::CORNER);
    curve.addPoint(at(2, 2), ParametricCurve::CORNER);

    // Action
    java::ArrayList<java::ArrayList<Vector3Dd> > contours =
        ParametricCurvePainter::calculateInteriorContours(&curve);

    // Assert
    ASSERT_EQ(contours.size(), 2);
    EXPECT_EQ(contours.get(0).size(), 3);
    EXPECT_EQ(contours.get(1).size(), 3);
    EXPECT_NEAR(contours.get(1).get(0).x(), 1, EPS);
    EXPECT_NEAR(contours.get(1).get(2).y(), 2, EPS);
}
