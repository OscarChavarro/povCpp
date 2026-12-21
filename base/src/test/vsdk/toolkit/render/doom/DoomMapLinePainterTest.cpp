#include <gtest/gtest.h>

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapLineFrame.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapLineSideFrame.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerPlanView.h"
#include "vsdk/toolkit/render/doom/DoomMapLinePainter.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"
#include "vsdk/toolkit/render/gizmo/Gizmo3DDrawList.h"

/*
C++ counterpart of Java's `DoomMapLinePainterTest`: a line from the vertex 17
at (-50, 0) to the vertex 18 at (50, 0) with the heights 0, 72 and 128, seen in
a view of 400 x 200 pixels.
*/
namespace {

const double EPS = 1.0e-6;

/// A text of 40 x 20 pixels
class FixedTextMeasurer : public InputGizmo2DPainter::TextMeasurer {
  public:
    int getTextWidth(const java::String& /*text*/, int /*fontSize*/) const override
    {
        return 40;
    }

    int getTextHeight(int /*fontSize*/) const override
    {
        return 20;
    }
};

DoomMapVertexColumn column(int index, int x)
{
    java::ArrayList<int> heights;
    heights.add(0);
    heights.add(72);
    heights.add(128);
    return DoomMapVertexColumn(index, Vector2Di(x, 0), heights);
}

java::ArrayList<DoomMapLineFrame> frames()
{
    java::ArrayList<DoomMapLineFrame> made;
    made.add(DoomMapLineFrame(3, column(17, -50), column(18, 50)));
    return made;
}

/// A plan view where a map unit is a pixel
void placePlanCamera(Camera* camera)
{
    const double half = 100.0 * DoomViewerPlanView::FILL;
    camera->updateViewportResize(400, 200);
    DoomViewerPlanView::frame(camera, Vector3Dd(-half, -half, 0), Vector3Dd(half, half, 128));
    camera->updateVectors();
}

/// The eyes of a player at a distance of the line, looking at it
void placeEyes(Camera* camera, double distance)
{
    camera->updateViewportResize(400, 200);
    camera->setPosition(Vector3Dd(0, -distance, 72));
    camera->setUpDirect(Vector3Dd(0, 0, 1));
    camera->setFocusedPositionMaintainingOrthogonality(Vector3Dd(0, 1000, 72));
    camera->setFov(90.0);
    camera->setNearPlaneDistance(1.0);
    camera->updateVectors();
}

java::ArrayList<DoomMapLineSideFrame> sides(int startX, int endX)
{
    java::ArrayList<DoomMapLineSideFrame> made;
    made.add(DoomMapLineSideFrame(5, 2, DoomMapLineFrame(3, column(17, startX), column(18, endX))));
    return made;
}

/// The least (0) and the greatest (1) y of the mark of the lowest height, after the lines of the three heights
void extentOfTheMark(const java::ArrayList<DoomMapLineSideFrame>& edges, double width, double markLength,
                     double outExtent[2])
{
    Gizmo3DDrawList list;
    Camera camera;
    placePlanCamera(&camera);
    DoomMapLinePainter::paintSides(&list, edges, &camera, width, markLength);
    const Gizmo3DDrawList::Primitive& triangles = list.getPrimitives().get(0);
    ASSERT_EQ(triangles.getNumberOfVertices(), 6 * 6);
    outExtent[0] = 1000.0;
    outExtent[1] = -1000.0;
    for ( int i = 18; i < 24; i++ ) {
        EXPECT_NEAR(java::Math::abs(triangles.getVertex(i).x()), width / 2.0, EPS);
        outExtent[0] = java::Math::min(outExtent[0], triangles.getVertex(i).y());
        outExtent[1] = java::Math::max(outExtent[1], triangles.getVertex(i).y());
    }
}

}

TEST(DoomMapLinePainterTest, given_planView_when_framesPainted_then_aYellowQuadrilateralAtEachHeight)
{
    // Arrange
    Gizmo3DDrawList list;
    Camera camera;
    placePlanCamera(&camera);

    // Action
    DoomMapLinePainter::paintFrames(&list, frames(), &camera, true);

    // Assert: the vertical lines are points from above, without quadrilaterals
    ASSERT_EQ(list.getPrimitives().size(), 1);
    const Gizmo3DDrawList::Primitive& triangles = list.getPrimitives().get(0);
    EXPECT_TRUE(triangles.getKind() == Gizmo3DDrawList::Kind::TRIANGLES);
    ASSERT_EQ(triangles.getNumberOfVertices(), 3 * 6);
    for ( int i = 0; i < 18; i++ ) {
        EXPECT_NEAR(java::Math::abs(triangles.getVertex(i).x()), 50.0, EPS);
        EXPECT_NEAR(java::Math::abs(triangles.getVertex(i).y()), DoomMapLinePainter::EMPHASIZED_WIDTH / 2.0, EPS);
    }
    EXPECT_NEAR(triangles.getColor(0).r(), 1.0, EPS);
    EXPECT_NEAR(triangles.getColor(0).g(), 1.0, EPS);
    EXPECT_NEAR(triangles.getColor(0).b(), 0.0, EPS);
}

TEST(DoomMapLinePainterTest, given_eyesOfThePlayer_when_framesPainted_then_theSameWidthInPixelsAtAnyDistance)
{
    for ( double distance = 100.0; distance < 1000.0; distance *= 3.0 ) {
        // Arrange
        Gizmo3DDrawList list;
        Camera camera;
        placeEyes(&camera, distance);

        // Action
        DoomMapLinePainter::paintFrames(&list, frames(), &camera, false);

        // Assert: the line at the height 72 goes through the center of the view
        const Gizmo3DDrawList::Primitive& triangles = list.getPrimitives().get(0);
        ASSERT_EQ(triangles.getNumberOfVertices(), 5 * 6);
        Vector3Dd one;
        Vector3Dd other;
        ASSERT_TRUE(camera.projectPoint(triangles.getVertex(6), &one));
        ASSERT_TRUE(camera.projectPoint(triangles.getVertex(11), &other));
        EXPECT_NEAR(one.x(), other.x(), 1.0e-3);
        EXPECT_NEAR(java::Math::abs(one.y() - other.y()), DoomMapLinePainter::WIDTH, 1.0e-3);
    }
}

TEST(DoomMapLinePainterTest, given_lineThatGoesBehindThePlayer_when_framesPainted_then_onlyItsPartInFront)
{
    // Arrange: the player on the line looks along it, from its middle and a little to its side
    Gizmo3DDrawList list;
    Camera camera;
    camera.updateViewportResize(400, 200);
    camera.setPosition(Vector3Dd(0, 5, 40));
    camera.setUpDirect(Vector3Dd(0, 0, 1));
    camera.setFocusedPositionMaintainingOrthogonality(Vector3Dd(1000, 5, 40));
    camera.setNearPlaneDistance(1.0);
    camera.updateVectors();

    // Action
    DoomMapLinePainter::paintFrames(&list, frames(), &camera, false);

    // Assert: the vertical line behind is not there
    const Gizmo3DDrawList::Primitive& triangles = list.getPrimitives().get(0);
    EXPECT_EQ(triangles.getNumberOfVertices(), 4 * 6);
    for ( int i = 0; i < triangles.getNumberOfVertices(); i++ ) {
        EXPECT_GT(triangles.getVertex(i).x(), 0.9);
    }
}

TEST(DoomMapLinePainterTest, given_planView_when_labelsPainted_then_theNumbersBeyondTheEnds)
{
    // Arrange
    FixedTextMeasurer measurer;
    Gizmo2DDrawList list;
    Camera camera;
    placePlanCamera(&camera);

    // Action
    DoomMapLinePainter::paintLabels(&list, frames().get(0), &camera, &measurer);

    // Assert
    const double distance = DoomMapLinePainter::LABEL_GAP + 20.0;
    const java::ArrayList<Gizmo2DDrawList::Primitive> labels = list.getPrimitivesInDrawingOrder();
    ASSERT_EQ(labels.size(), 2);
    EXPECT_STREQ(labels.get(0).getText().c_str(), "17");
    EXPECT_NEAR(labels.get(0).getX(0), 150.0 - distance, EPS);
    EXPECT_NEAR(labels.get(0).getY(0), 100.0, EPS);
    EXPECT_STREQ(labels.get(1).getText().c_str(), "18");
    EXPECT_NEAR(labels.get(1).getX(0), 250.0 + distance, EPS);
    EXPECT_NEAR(labels.get(1).getColor().b(), 0.0, EPS);
}

TEST(DoomMapLinePainterTest, given_endOutOfTheView_when_labelsPainted_then_onlyTheOther)
{
    // Arrange
    FixedTextMeasurer measurer;
    Gizmo2DDrawList list;
    Camera camera;
    placePlanCamera(&camera);
    camera.setPosition(camera.getPosition().add(Vector3Dd(200, 0, 0)));
    camera.updateVectors();

    // Action
    DoomMapLinePainter::paintLabels(&list, frames().get(0), &camera, &measurer);

    // Assert: over the end, as there is no direction
    const java::ArrayList<Gizmo2DDrawList::Primitive> labels = list.getPrimitivesInDrawingOrder();
    ASSERT_EQ(labels.size(), 1);
    EXPECT_STREQ(labels.get(0).getText().c_str(), "18");
    EXPECT_NEAR(labels.get(0).getX(0), 50.0, EPS);
    EXPECT_NEAR(labels.get(0).getY(0), 90.0 - DoomMapLinePainter::LABEL_GAP, EPS);
}

TEST(DoomMapLinePainterTest, given_edgesInBothDirections_when_sidesPainted_then_theMarkFromTheMiddleToTheRight)
{
    // Action: to the east the right is the south, and to the west it is the north
    double east[2] = { 0.0, 0.0 };
    double west[2] = { 0.0, 0.0 };
    extentOfTheMark(sides(-50, 50), DoomMapLinePainter::RING_SIDE_WIDTH, DoomMapLinePainter::MARK_LENGTH, east);
    extentOfTheMark(sides(50, -50), DoomMapLinePainter::SELECTED_SIDE_WIDTH,
                    DoomMapLinePainter::EMPHASIZED_MARK_LENGTH, west);

    // Assert
    EXPECT_NEAR(east[0], -DoomMapLinePainter::MARK_LENGTH, EPS);
    EXPECT_NEAR(east[1], 0.0, EPS);
    EXPECT_NEAR(west[0], 0.0, EPS);
    EXPECT_NEAR(west[1], DoomMapLinePainter::EMPHASIZED_MARK_LENGTH, EPS);
}

TEST(DoomMapLinePainterTest, given_shortEdge_when_sidesPainted_then_theMarkInProportionToIt)
{
    // Action
    double extent[2] = { 0.0, 0.0 };
    extentOfTheMark(sides(-5, 5), DoomMapLinePainter::RING_SIDE_WIDTH, DoomMapLinePainter::MARK_LENGTH, extent);

    // Assert
    EXPECT_NEAR(extent[0], -10.0 * DoomMapLinePainter::MARK_PROPORTION, EPS);
}

TEST(DoomMapLinePainterTest, given_eyesOfThePlayer_when_sidesPainted_then_aMarkAtEachHeight)
{
    // Arrange
    Gizmo3DDrawList list;
    Camera camera;
    placeEyes(&camera, 100.0);

    // Action
    DoomMapLinePainter::paintSides(&list, sides(-50, 50), &camera, DoomMapLinePainter::WIDTH,
                                   DoomMapLinePainter::MARK_LENGTH);

    // Assert: the mark at the height of the eyes is seen along its direction, without quadrilateral
    EXPECT_EQ(list.getPrimitives().get(0).getNumberOfVertices(), (5 + 2) * 6);
}
