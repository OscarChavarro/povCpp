#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/surface/polygon/Polygon2D.h"
#include "vsdk/toolkit/environment/material/RendererConfiguration.h"
#include "vsdk/toolkit/render/Polygon2DPainter.h"
#include "vsdk/toolkit/render/gizmo/Gizmo3DDrawList.h"

/*
C++ counterpart of Java's `Polygon2DPainterTest`.
*/
namespace {

const double EPS = 1.0e-9;
const ColorRgb RED(1, 0, 0);

void initPolygon(Polygon2D& polygon)
{
    polygon.addVertex(0, 0);
    polygon.addVertex(4, 0);
    polygon.addVertex(4, 4);
    polygon.addVertex(0, 4);
    polygon.nextLoop();
    polygon.addVertex(1, 1);
    polygon.addVertex(2, 1);
    polygon.addVertex(1, 2);
}

}

TEST(Polygon2DPainterTest, given_polygon_when_contoursPainted_then_closedOutlinesOnThePlaneYZero)
{
    // 1. Arrange
    Polygon2D polygon;
    Gizmo3DDrawList list;

    initPolygon(polygon);

    // Action
    Polygon2DPainter::paintContours(&list, &polygon, RED);

    // Assert
    ASSERT_EQ(list.getPrimitives().size(), 1);
    const Gizmo3DDrawList::Primitive& lines = list.getPrimitives().get(0);
    EXPECT_EQ(lines.getKind(), Gizmo3DDrawList::Kind::LINES);
    EXPECT_EQ(lines.getNumberOfVertices(), (4 + 3) * 2);
    EXPECT_EQ(lines.getLineWidth(), Polygon2DPainter::CONTOUR_LINE_WIDTH);
    EXPECT_EQ(lines.getColor(0).distance(RED), 0.0);
    // The last segment of the square closes it, and (x, y) is (x, 0, y)
    EXPECT_NEAR(lines.getVertex(6).x(), 0, EPS);
    EXPECT_NEAR(lines.getVertex(6).z(), 4, EPS);
    EXPECT_NEAR(lines.getVertex(7).x(), 0, EPS);
    EXPECT_NEAR(lines.getVertex(7).y(), 0, EPS);
    EXPECT_NEAR(lines.getVertex(7).z(), 0, EPS);
}

TEST(Polygon2DPainterTest, given_polygon_when_verticesPainted_then_onePointPerVertex)
{
    // 1. Arrange
    Polygon2D polygon;
    Gizmo3DDrawList list;

    initPolygon(polygon);

    // Action
    Polygon2DPainter::paintVertices(&list, &polygon, RED);

    // Assert
    ASSERT_EQ(list.getPrimitives().size(), 1);
    const Gizmo3DDrawList::Primitive& points = list.getPrimitives().get(0);
    EXPECT_EQ(points.getKind(), Gizmo3DDrawList::Kind::POINTS);
    EXPECT_EQ(points.getNumberOfVertices(), 7);
    EXPECT_EQ(points.getPointSize(), Polygon2DPainter::VERTEX_POINT_SIZE);
    EXPECT_NEAR(points.getVertex(4).z(), 1, EPS);
}

TEST(Polygon2DPainterTest, given_configurationWithoutPoints_when_painted_then_onlyTheContours)
{
    // 1. Arrange
    Polygon2D polygon;
    Gizmo3DDrawList list;
    RendererConfiguration quality;

    initPolygon(polygon);
    quality.setWires(true);
    quality.setPoints(false);

    // Action
    Polygon2DPainter::paint(&list, &polygon, &quality, RED);

    // Assert
    ASSERT_EQ(list.getPrimitives().size(), 1);
    EXPECT_EQ(list.getPrimitives().get(0).getKind(),
        Gizmo3DDrawList::Kind::LINES);
}
