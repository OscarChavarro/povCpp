#include <gtest/gtest.h>

#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerPlanView.h"

/*
C++ counterpart of Java's `DoomViewerPlanViewTest`: the plan view of boxes in
a view of 400 x 200 pixels.
*/
namespace {

const double EPS = 1.0e-6;

}

TEST(DoomViewerPlanViewTest, given_box_when_framed_then_orthogonalAndLookingDownWithTheNorthUp)
{
    // Arrange
    Camera camera;
    camera.updateViewportResize(400, 200);

    // Action
    DoomViewerPlanView::frame(&camera, Vector3Dd(-100, -50, -8), Vector3Dd(300, 150, 72));

    // Assert
    EXPECT_EQ(camera.getProjectionMode(), +Camera::PROJECTION_MODE_ORTHOGONAL);
    EXPECT_NEAR(camera.getPosition().x(), 100.0, EPS);
    EXPECT_NEAR(camera.getPosition().y(), 50.0, EPS);
    EXPECT_NEAR(camera.getFront().z(), -1.0, EPS);
    EXPECT_NEAR(camera.getUp().y(), 1.0, EPS);
    EXPECT_NEAR(camera.getLeft().x(), -1.0, EPS);
}

TEST(DoomViewerPlanViewTest, given_wideBox_when_framed_then_itsWidthFillsTheView)
{
    // Arrange
    Camera camera;
    Vector3Dd pixel;
    camera.updateViewportResize(400, 200);

    // Action
    DoomViewerPlanView::frame(&camera, Vector3Dd(0, 0, 0), Vector3Dd(1000, 100, 0));

    // Assert: the right side, at 90% of the half of the view
    camera.updateVectors();
    EXPECT_TRUE(camera.projectPoint(Vector3Dd(1000, 50, 0), &pixel));
    EXPECT_NEAR(pixel.x(), 380.0, EPS);
}

TEST(DoomViewerPlanViewTest, given_highBox_when_framed_then_itsHeightFillsTheView)
{
    // Arrange
    Camera camera;
    Vector3Dd pixel;
    camera.updateViewportResize(400, 200);

    // Action
    DoomViewerPlanView::frame(&camera, Vector3Dd(0, 0, 0), Vector3Dd(100, 1000, 0));

    // Assert
    camera.updateVectors();
    EXPECT_TRUE(camera.projectPoint(Vector3Dd(50, 1000, 0), &pixel));
    EXPECT_NEAR(pixel.y(), 10.0, EPS);
}
