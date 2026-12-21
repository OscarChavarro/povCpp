#include <gtest/gtest.h>

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomBspNode.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomBspPartitionLine.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerPlanView.h"
#include "vsdk/toolkit/render/doom/DoomBspNodePainter.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"
#include "vsdk/toolkit/render/gizmo/Gizmo3DDrawList.h"

/*
C++ counterpart of Java's `DoomBspNodePainterTest`: a node with its partition
from (0, 0) in the direction (64, 0), its right box from (-50, -50) to (50, 0)
and its left box from (-50, 0) to (50, 50), at the height 128, seen in a plan
view of 400 x 200 pixels where a map unit is a pixel.
*/
namespace {

const double EPS = 1.0e-6;
const ColorRgb RED(1.0, 0.0, 0.0);
const ColorRgb BLUE(0.0, 0.0, 1.0);

DoomBspNode node()
{
    return DoomBspNode(Vector2Di(0, 0), Vector2Di(64, 0), Bounds2Di(Vector2Di(-50, -50), Vector2Di(50, 0)),
                       Bounds2Di(Vector2Di(-50, 0), Vector2Di(50, 50)), 0, 1);
}

void placePlanCamera(Camera* camera)
{
    const double half = 100.0 * DoomViewerPlanView::FILL;
    camera->updateViewportResize(400, 200);
    DoomViewerPlanView::frame(camera, Vector3Dd(-half, -half, 0), Vector3Dd(half, half, 128));
    camera->updateVectors();
}

void expectColor(const Gizmo3DDrawList::Primitive& primitive, double r, double g, double b)
{
    const ColorRgb& color = primitive.getColor(0);
    EXPECT_NEAR(color.getR(), r, EPS);
    EXPECT_NEAR(color.getG(), g, EPS);
    EXPECT_NEAR(color.getB(), b, EPS);
}

}

TEST(DoomBspNodePainterTest, FramesThenPartitionThenArrowAndSquare)
{
    // Arrange
    Camera camera;
    placePlanCamera(&camera);
    Gizmo3DDrawList list;
    const DoomBspPartitionLine partition(Vector2Dd(-100.0, 0.0), Vector2Dd(100.0, 0.0));

    // Action
    DoomBspNodePainter::paintNode(&list, node(), &partition, 128.0, &camera, &RED, &BLUE);

    // Assert
    ASSERT_EQ(list.getPrimitives().size(), 4);
    const Gizmo3DDrawList::Primitive& rightFrame = list.getPrimitives().get(0);
    const Gizmo3DDrawList::Primitive& leftFrame = list.getPrimitives().get(1);
    const Gizmo3DDrawList::Primitive& line = list.getPrimitives().get(2);
    const Gizmo3DDrawList::Primitive& figure = list.getPrimitives().get(3);
    EXPECT_EQ(rightFrame.getNumberOfVertices(), 4 * 6);
    EXPECT_EQ(leftFrame.getNumberOfVertices(), 4 * 6);
    EXPECT_EQ(line.getNumberOfVertices(), 6);
    EXPECT_EQ(figure.getNumberOfVertices(), 6 + 3 + 6);
    expectColor(rightFrame, 1.0, 0.0, 0.0);
    expectColor(leftFrame, 0.0, 0.0, 1.0);
    expectColor(line, 0.0, 1.0, 1.0);
    expectColor(figure, 1.0, 0.0, 1.0);
    for ( int i = 0; i < figure.getNumberOfVertices(); i++ ) {
        EXPECT_NEAR(figure.getVertex(i).z(), 128.0, EPS);
    }
    // The partition line is PARTITION_WIDTH pixels wide
    EXPECT_NEAR(java::Math::abs(line.getVertex(0).y()), DoomBspNodePainter::PARTITION_WIDTH / 2.0, EPS);
}

TEST(DoomBspNodePainterTest, ArrowEndsAtTheDirectionWithAFlatHead)
{
    // Arrange
    Camera camera;
    placePlanCamera(&camera);
    Gizmo3DDrawList list;

    // Action
    DoomBspNodePainter::paintNode(&list, node(), nullptr, 128.0, &camera, nullptr, nullptr);

    // Assert: the yellow frames and the figure, without the partition line
    ASSERT_EQ(list.getPrimitives().size(), 3);
    expectColor(list.getPrimitives().get(0), 1.0, 1.0, 0.0);
    const Gizmo3DDrawList::Primitive& figure = list.getPrimitives().get(2);
    const double baseX = 64.0 - DoomBspNodePainter::HEAD_LENGTH;
    // The shaft goes from the origin to the base of the head
    EXPECT_NEAR(figure.getVertex(0).x(), 0.0, EPS);
    EXPECT_NEAR(figure.getVertex(1).x(), baseX, EPS);
    // The head: the tip and the two corners of its base
    EXPECT_NEAR(figure.getVertex(6).x(), 64.0, EPS);
    EXPECT_NEAR(figure.getVertex(6).y(), 0.0, EPS);
    EXPECT_NEAR(figure.getVertex(7).x(), baseX, EPS);
    EXPECT_NEAR(figure.getVertex(7).y(), DoomBspNodePainter::HEAD_WIDTH / 2.0, EPS);
    EXPECT_NEAR(figure.getVertex(8).y(), -DoomBspNodePainter::HEAD_WIDTH / 2.0, EPS);
    // The square of the origin
    const double half = DoomBspNodePainter::ORIGIN_SIZE / 2.0;
    EXPECT_NEAR(figure.getVertex(9).x(), -half, EPS);
    EXPECT_NEAR(figure.getVertex(9).y(), -half, EPS);
    EXPECT_NEAR(figure.getVertex(11).x(), half, EPS);
    EXPECT_NEAR(figure.getVertex(11).y(), half, EPS);
}

TEST(DoomBspNodePainterTest, ShortArrowKeepsAShaft)
{
    // Arrange
    Camera camera;
    placePlanCamera(&camera);
    Gizmo3DDrawList list;
    const DoomBspNode shortNode(Vector2Di(0, 0), Vector2Di(0, 20), Bounds2Di(), Bounds2Di(), 0, 1);

    // Action
    DoomBspNodePainter::paintNode(&list, shortNode, nullptr, 0.0, &camera, nullptr, nullptr);

    // Assert: empty boxes have no frames, and the head is half of the arrow
    ASSERT_EQ(list.getPrimitives().size(), 1);
    const Gizmo3DDrawList::Primitive& figure = list.getPrimitives().get(0);
    EXPECT_NEAR(figure.getVertex(6).y(), 20.0, EPS);
    EXPECT_NEAR(figure.getVertex(7).y(), 10.0, EPS);
}

TEST(DoomBspNodePainterTest, LabelsOfTheNodeAndOfItsFrames)
{
    // Arrange
    Camera camera;
    placePlanCamera(&camera);
    Gizmo2DDrawList labels;

    // Action
    DoomBspNodePainter::paintLabels(&labels, 5, false, node(), 128.0, &camera, &RED, &BLUE);

    // Assert
    const java::ArrayList<Gizmo2DDrawList::Primitive> primitives = labels.getPrimitivesInDrawingOrder();
    ASSERT_EQ(primitives.size(), 3);
    EXPECT_STREQ(primitives.get(0).getText().c_str(), "5");
    EXPECT_STREQ(primitives.get(1).getText().c_str(), "right: 0");
    EXPECT_NEAR(primitives.get(1).getColor().getR(), 1.0, EPS);
    EXPECT_NEAR(primitives.get(2).getColor().getB(), 1.0, EPS);
    EXPECT_STREQ(primitives.get(2).getText().c_str(), "left: 1");
    // The number is at the right of the square, in the middle of the view
    EXPECT_NEAR(primitives.get(0).getX(0),
                200.0 + DoomBspNodePainter::ORIGIN_SIZE / 2.0 + DoomBspNodePainter::LABEL_GAP, 1.0e-3);
}

TEST(DoomBspNodePainterTest, TheRootSaysItIs)
{
    // Arrange
    Camera camera;
    placePlanCamera(&camera);
    Gizmo2DDrawList labels;

    // Action
    DoomBspNodePainter::paintLabels(&labels, 237, true, node(), 128.0, &camera, nullptr, nullptr);

    // Assert
    EXPECT_STREQ(labels.getPrimitivesInDrawingOrder().get(0).getText().c_str(), "237 (root)");
    EXPECT_STREQ(DoomBspNodePainter::getName(12, false).c_str(), "12");
    EXPECT_STREQ(DoomBspNodePainter::getChildName(258).c_str(), "258");
    EXPECT_STREQ(DoomBspNodePainter::getChildName(59 | DoomBspNode::LEAF_FLAG).c_str(), "s59");
}
