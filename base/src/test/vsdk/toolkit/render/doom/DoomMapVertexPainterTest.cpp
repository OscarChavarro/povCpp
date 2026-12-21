#include <gtest/gtest.h>

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapVertexColumn.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerPlanView.h"
#include "vsdk/toolkit/render/doom/DoomMapVertexPainter.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"
#include "vsdk/toolkit/render/gizmo/Gizmo3DDrawList.h"

/*
C++ counterpart of Java's `DoomMapVertexPainterTest`: a vertex at (100, 200)
with the heights 0, 72 and 128, seen in a view of 400 x 200 pixels.
*/
namespace {

const double EPS = 1.0e-6;

DoomMapVertexColumn column()
{
    java::ArrayList<int> heights;
    heights.add(0);
    heights.add(72);
    heights.add(128);
    return DoomMapVertexColumn(17, Vector2Di(100, 200), heights);
}

/// A plan view that shows halfHeight map units around the vertex up and down
void placePlanCamera(Camera* camera, double halfHeight)
{
    const double half = halfHeight * DoomViewerPlanView::FILL;
    camera->updateViewportResize(400, 200);
    DoomViewerPlanView::frame(camera, Vector3Dd(100 - half, 200 - half, 0), Vector3Dd(100 + half, 200 + half, 128));
    camera->updateVectors();
}

/// Every text is 100 x 20 pixels
class FixedTextMeasurer : public InputGizmo2DPainter::TextMeasurer {
  public:
    int getTextWidth(const java::String& /*text*/, int /*fontSize*/) const override
    {
        return 100;
    }

    int getTextHeight(int /*fontSize*/) const override
    {
        return 20;
    }
};

}

TEST(DoomMapVertexPainterTest, given_column_when_boxPainted_then_twelveEdgesFromTheLowestToTheHighest)
{
    // Arrange
    Gizmo3DDrawList list;

    // Action
    DoomMapVertexPainter::paintBox(&list, column(), 8.0, false);

    // Assert
    ASSERT_EQ(list.getPrimitives().size(), 1);
    const Gizmo3DDrawList::Primitive& edges = list.getPrimitives().get(0);
    EXPECT_TRUE(edges.getKind() == Gizmo3DDrawList::Kind::LINES);
    ASSERT_EQ(edges.getNumberOfVertices(), 24);
    for ( int i = 0; i < 24; i++ ) {
        const Vector3Dd& vertex = edges.getVertex(i);
        EXPECT_NEAR(java::Math::abs(vertex.x() - 100.0), 4.0, EPS);
        EXPECT_NEAR(java::Math::abs(vertex.y() - 200.0), 4.0, EPS);
        EXPECT_TRUE(vertex.z() == 0.0 || vertex.z() == 128.0);
    }
}

TEST(DoomMapVertexPainterTest, given_column_when_pointsPainted_then_aRedPointAtEachHeight)
{
    // Arrange
    Gizmo3DDrawList list;

    // Action
    DoomMapVertexPainter::paintPoints(&list, column(), true);

    // Assert
    const Gizmo3DDrawList::Primitive& points = list.getPrimitives().get(0);
    EXPECT_TRUE(points.getKind() == Gizmo3DDrawList::Kind::POINTS);
    ASSERT_EQ(points.getNumberOfVertices(), 3);
    EXPECT_NEAR(points.getVertex(1).z(), 72.0, EPS);
    EXPECT_NEAR(points.getColor(0).r(), 1.0, EPS);
    EXPECT_NEAR(points.getColor(0).g(), 0.0, EPS);
    EXPECT_NEAR(points.getPointSize(), DoomMapVertexPainter::EMPHASIZED_POINT_SIZE, EPS);
}

TEST(DoomMapVertexPainterTest, given_planView_when_labelPainted_then_theIndexBesideTheSquare)
{
    // Arrange
    Gizmo2DDrawList list;
    Camera camera;
    placePlanCamera(&camera, 100.0);

    // Action
    DoomMapVertexPainter::paintLabel(&list, column(), &camera, 8.0, false);

    // Assert: a map unit is a pixel, and the vertex is at the center of the view
    const java::ArrayList<Gizmo2DDrawList::Primitive> labels = list.getPrimitivesInDrawingOrder();
    ASSERT_EQ(labels.size(), 1);
    EXPECT_STREQ(labels.get(0).getText().c_str(), "17");
    EXPECT_NEAR(labels.get(0).getX(0), 200.0 + 4.0 + DoomMapVertexPainter::LABEL_GAP, EPS);
    EXPECT_NEAR(labels.get(0).getY(0), 100.0, EPS);
}

TEST(DoomMapVertexPainterTest, given_vertexOutOfTheView_when_labelPainted_then_nothing)
{
    // Arrange
    Gizmo2DDrawList list;
    Camera camera;
    placePlanCamera(&camera, 100.0);
    camera.setPosition(camera.getPosition().add(Vector3Dd(1000, 0, 0)));
    camera.updateVectors();

    // Action
    DoomMapVertexPainter::paintLabel(&list, column(), &camera, 8.0, false);

    // Assert
    EXPECT_TRUE(list.isEmpty());
}

TEST(DoomMapVertexPainterTest, given_camera_when_boxSized_then_neverLostInThePlanView)
{
    // Arrange
    Camera near;
    Camera far;
    Camera perspective;
    placePlanCamera(&near, 100.0);
    placePlanCamera(&far, 2000.0);

    // Action / Assert: 20 map units per pixel in the far view
    EXPECT_NEAR(DoomMapVertexPainter::getBoxSize(near), 10.0, EPS);
    EXPECT_NEAR(DoomMapVertexPainter::getBoxSize(far), 200.0, EPS);
    EXPECT_NEAR(DoomMapVertexPainter::getBoxSize(perspective), DoomMapVertexPainter::BOX_SIZE, EPS);
}

TEST(DoomMapVertexPainterTest, given_vertexNearTheRightSide_when_notePainted_then_wholeInsideTheView)
{
    // Arrange
    FixedTextMeasurer measurer;
    Gizmo2DDrawList list;
    Camera camera;
    placePlanCamera(&camera, 100.0);

    // Action: the vertex is at the pixel (390, 100)
    DoomMapVertexPainter::paintNote(&list, Vector3Dd(290, 200, 0), "note", &camera, &measurer);

    // Assert
    const java::ArrayList<Gizmo2DDrawList::Primitive> labels = list.getPrimitivesInDrawingOrder();
    ASSERT_EQ(labels.size(), 1);
    EXPECT_STREQ(labels.get(0).getText().c_str(), "note");
    EXPECT_NEAR(labels.get(0).getX(0), 350.0 - DoomMapVertexPainter::NOTE_GAP, EPS);
    EXPECT_NEAR(labels.get(0).getY(0), 90.0 - DoomMapVertexPainter::NOTE_GAP, EPS);
}
