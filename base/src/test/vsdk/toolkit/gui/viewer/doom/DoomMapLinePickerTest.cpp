#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapLineFrame.h"
#include "vsdk/toolkit/environment/scene/doom/DoomSurface.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomMapLinePicker.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerPlanView.h"

/*
C++ counterpart of Java's `DoomMapLinePickerTest`: the line 0 from (0, 0) to
(100, 0) and the line 1 from (100, 0) to (100, 60), from 0 to 128, and a floor
with the corners (0, 0), (100, 0), (100, 60) and (0, 60), in a plan view where
a map unit is a pixel and (0, 0) is the pixel (200, 100).
*/
namespace {

DoomMapVertexColumn column(int index, int x, int y)
{
    java::ArrayList<int> heights;
    heights.add(0);
    heights.add(128);
    return DoomMapVertexColumn(index, Vector2Di(x, y), heights);
}

DoomMapLinePicker picker(int surfaceKind)
{
    java::ArrayList<DoomMapLineFrame> frames;
    frames.add(DoomMapLineFrame(0, column(0, 0, 0), column(1, 100, 0)));
    frames.add(DoomMapLineFrame(1, column(1, 100, 0), column(2, 100, 60)));
    java::ArrayList<Vector3Dd> vertices;
    vertices.add(Vector3Dd(0, 0, 0));
    vertices.add(Vector3Dd(100, 0, 0));
    vertices.add(Vector3Dd(100, 60, 0));
    vertices.add(Vector3Dd(0, 60, 0));
    DoomMapLinePicker made(frames);
    made.addSurface(DoomSurface(surfaceKind, java::String(), 0, vertices, java::ArrayList<Vector2Dd>()));
    return made;
}

void placePlanCamera(Camera* camera)
{
    const double half = 100.0 * DoomViewerPlanView::FILL;
    camera->updateViewportResize(400, 200);
    DoomViewerPlanView::frame(camera, Vector3Dd(-half, -half, 0), Vector3Dd(half, half, 128));
}

}

TEST(DoomMapLinePickerTest, given_pointerNearALineOfTheMap_when_picked_then_itsIndex)
{
    // Arrange
    Camera camera;
    DoomMapLinePick bottom;
    DoomMapLinePick right;
    placePlanCamera(&camera);

    // Action
    const bool bottomPicked = picker(DoomSurface::FLOOR).pick(&camera, 270.0, 107.0, &bottom);
    const bool rightPicked = picker(DoomSurface::FLOOR).pick(&camera, 305.0, 70.0, &right);

    // Assert
    EXPECT_TRUE(bottomPicked);
    EXPECT_EQ(bottom.getKind(), DoomMapLinePick::MAP_LINE);
    EXPECT_EQ(bottom.getLine(), 0);
    EXPECT_NEAR(bottom.getPosition().x(), 70.0, 1.0e-6);
    EXPECT_NEAR(bottom.getPosition().y(), 0.0, 1.0e-6);
    EXPECT_TRUE(bottom.getNote("lineDefs").isEmpty());
    EXPECT_TRUE(rightPicked);
    EXPECT_EQ(right.getLine(), 1);
}

TEST(DoomMapLinePickerTest, given_pointerBeyondAnEnd_when_picked_then_onlyInsideTheRoundEnd)
{
    // Arrange
    Camera camera;
    DoomMapLinePick pick;
    placePlanCamera(&camera);

    // Action / Assert
    EXPECT_TRUE(picker(DoomSurface::WALL).pick(&camera, 192.0, 106.0, &pick));
    EXPECT_EQ(pick.getLine(), 0);
    EXPECT_FALSE(picker(DoomSurface::WALL).pick(&camera, 190.0, 109.0, &pick));
}

TEST(DoomMapLinePickerTest, given_edgeThatOnlyTheModelHas_when_picked_then_itsKindAndNoIndex)
{
    // Arrange
    Camera camera;
    DoomMapLinePick side;
    DoomMapLinePick diagonal;
    placePlanCamera(&camera);

    // Action: the upper side of the floor, and the middle of its diagonal from (0, 0)
    const bool sidePicked = picker(DoomSurface::FLOOR).pick(&camera, 230.0, 38.0, &side);
    const bool diagonalPicked = picker(DoomSurface::FLOOR).pick(&camera, 250.0, 70.0, &diagonal);

    // Assert
    EXPECT_TRUE(sidePicked);
    EXPECT_EQ(side.getKind(), DoomMapLinePick::BSP_EDGE);
    EXPECT_EQ(side.getLine(), -1);
    EXPECT_STREQ(side.getNote("lineDefs").c_str(), "BSP only, not in lineDefs[]");
    EXPECT_TRUE(diagonalPicked);
    EXPECT_EQ(diagonal.getKind(), DoomMapLinePick::TRIANGULATION_EDGE);
    EXPECT_STREQ(diagonal.getNote("sideDefs").c_str(), "Triangulation only, not in sideDefs[]");
}

TEST(DoomMapLinePickerTest, given_edgeAsNearAsALineOfTheMap_when_picked_then_theLineOfTheMap)
{
    // Arrange
    Camera camera;
    DoomMapLinePick corner;
    DoomMapLinePick diagonal;
    placePlanCamera(&camera);

    // Action: beside the corner where the line 0 and the diagonal start, and near the corner, on the diagonal
    const bool cornerPicked = picker(DoomSurface::FLOOR).pick(&camera, 199.0, 100.0, &corner);
    const bool diagonalPicked = picker(DoomSurface::FLOOR).pick(&camera, 208.0, 95.2, &diagonal);

    // Assert
    EXPECT_TRUE(cornerPicked);
    EXPECT_EQ(corner.getKind(), DoomMapLinePick::MAP_LINE);
    EXPECT_EQ(corner.getLine(), 0);
    EXPECT_TRUE(diagonalPicked);
    EXPECT_EQ(diagonal.getKind(), DoomMapLinePick::MAP_LINE);
    EXPECT_EQ(diagonal.getLine(), 0);
}

TEST(DoomMapLinePickerTest, given_perspective_when_picked_then_theRadiusInPixelsAtTheDepthOfTheLine)
{
    // Arrange: 100 units up and down at the distance 100, so a map unit is a pixel at the height 128
    Camera camera;
    DoomMapLinePick pick;
    camera.updateViewportResize(400, 200);
    camera.setPosition(Vector3Dd(0, 0, 228));
    camera.setUpDirect(Vector3Dd(0, 1, 0));
    camera.setFocusedPositionMaintainingOrthogonality(Vector3Dd(0, 0, 0));
    camera.setFov(90.0);

    // Action / Assert
    EXPECT_TRUE(picker(DoomSurface::WALL).pick(&camera, 270.0, 111.0, &pick));
    EXPECT_EQ(pick.getLine(), 0);
    EXPECT_FALSE(picker(DoomSurface::WALL).pick(&camera, 270.0, 113.0, &pick));
}

TEST(DoomMapLinePickerTest, given_linesBehindThePerspectiveCamera_when_picked_then_none)
{
    // Arrange
    Camera camera;
    DoomMapLinePick pick;
    camera.updateViewportResize(400, 200);
    camera.setPosition(Vector3Dd(0, 0, 228));
    camera.setUpDirect(Vector3Dd(0, 1, 0));
    camera.setFocusedPositionMaintainingOrthogonality(Vector3Dd(0, 0, 500));

    // Action / Assert
    EXPECT_FALSE(picker(DoomSurface::WALL).pick(&camera, 200.0, 100.0, &pick));
}

TEST(DoomMapLinePickerTest, given_pointerAtEachSideOfALine_when_picked_then_theFrontAtItsRightAndTheBackAtItsLeft)
{
    // Arrange
    Camera camera;
    DoomMapLinePick below;
    DoomMapLinePick above;
    DoomMapLinePick edge;
    placePlanCamera(&camera);

    // Action: the line 0 goes to the right of the view, so its right is below it
    const bool belowPicked = picker(DoomSurface::WALL).pick(&camera, 250.0, 104.0, &below);
    const bool abovePicked = picker(DoomSurface::WALL).pick(&camera, 250.0, 96.0, &above);
    const bool edgePicked = picker(DoomSurface::FLOOR).pick(&camera, 230.0, 38.0, &edge);

    // Assert
    EXPECT_TRUE(belowPicked);
    EXPECT_EQ(below.getSide(), 0);
    EXPECT_TRUE(abovePicked);
    EXPECT_EQ(above.getLine(), 0);
    EXPECT_EQ(above.getSide(), 1);
    EXPECT_TRUE(edgePicked);
    EXPECT_EQ(edge.getSide(), -1);
}

TEST(DoomMapLinePickerTest, given_tiltedView_when_picked_then_theSideOnThePlaneOfTheLine)
{
    // Arrange: the eye at the south of the line 0, over it, looks at its middle at the height 128
    Camera camera;
    DoomMapLinePick nearer;
    DoomMapLinePick farther;
    camera.updateViewportResize(400, 200);
    camera.setPosition(Vector3Dd(50, -100, 158));
    camera.setUpDirect(Vector3Dd(0, 0, 1));
    camera.setFocusedPositionMaintainingOrthogonality(Vector3Dd(50, 0, 128));

    // Action
    const bool nearerPicked = picker(DoomSurface::WALL).pick(&camera, 200.0, 103.0, &nearer);
    const bool fartherPicked = picker(DoomSurface::WALL).pick(&camera, 200.0, 97.0, &farther);

    // Assert
    EXPECT_TRUE(nearerPicked);
    EXPECT_EQ(nearer.getLine(), 0);
    EXPECT_EQ(nearer.getSide(), 0);
    EXPECT_TRUE(fartherPicked);
    EXPECT_EQ(farther.getLine(), 0);
    EXPECT_EQ(farther.getSide(), 1);
}

TEST(DoomMapLinePickerTest, given_pointerBesideALineAndOnAnEdge_when_sidePicked_then_theSideOfTheLine)
{
    // Arrange
    Camera camera;
    DoomMapLinePick line;
    DoomMapLinePick side;
    DoomMapLinePick far;
    placePlanCamera(&camera);

    // Action: on the diagonal from (0, 0), 11 units over the line 0
    const bool linePicked = picker(DoomSurface::FLOOR).pick(&camera, 218.0, 89.0, &line);
    const bool sidePicked = picker(DoomSurface::FLOOR).pickSide(&camera, 218.0, 89.0, &side);
    const bool farPicked = picker(DoomSurface::FLOOR).pickSide(&camera, 250.0, 70.0, &far);

    // Assert
    EXPECT_TRUE(linePicked);
    EXPECT_EQ(line.getKind(), DoomMapLinePick::TRIANGULATION_EDGE);
    EXPECT_TRUE(sidePicked);
    EXPECT_EQ(side.getKind(), DoomMapLinePick::MAP_LINE);
    EXPECT_EQ(side.getLine(), 0);
    EXPECT_EQ(side.getSide(), 1);
    EXPECT_TRUE(farPicked);
    EXPECT_EQ(far.getKind(), DoomMapLinePick::TRIANGULATION_EDGE);
}
