#include <gtest/gtest.h>

#include <cmath>

#include "java/lang/Math.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/gui/CameraControllerGoogleEarth.h"
#include "vsdk/toolkit/gui/KeyEvent.h"
#include "vsdk/toolkit/gui/MouseEvent.h"

/**
C++ port of `java/base/src/test/vsdk/toolkit/gui/CameraControllerGoogleEarthTest.java`.
The camera controller that flies over the ground plane z = 0. The camera
of most tests is at (0, 0, 1000) and looks along +y with +z up.
*/

namespace {

const double EPSILON = 1.0e-9;

KeyEvent key(int keycode)
{
    KeyEvent event;
    event.keycode = keycode;
    return event;
}

MouseEvent mouse(int x, int y, int modifiers)
{
    MouseEvent event;
    event.setX(x);
    event.setY(y);
    event.setModifiers(modifiers);
    return event;
}

MouseEvent wheel(int clicks)
{
    MouseEvent event;
    event.setClicks(clicks);
    return event;
}

Camera cameraAt(double height)
{
    Camera camera;
    camera.setPosition(Vector3Dd(0, 0, height));
    camera.setFocusedPositionMaintainingOrthogonality(Vector3Dd(0, 10, height));
    return camera;
}

void assertVector(const Vector3Dd& actual, double x, double y, double z)
{
    EXPECT_NEAR(actual.x(), x, EPSILON);
    EXPECT_NEAR(actual.y(), y, EPSILON);
    EXPECT_NEAR(actual.z(), z, EPSILON);
}

} // namespace

TEST(CameraControllerGoogleEarthTest, given_wheelClicks_when_rolled_then_lowerOrRaiseByAHeightStepAndFitPlanes)
{
    // 1. Arrange
    Camera camera = cameraAt(1000);
    CameraControllerGoogleEarth controller(&camera);

    // Action
    bool lowered = controller.processMouseWheelEvent(wheel(-1));

    // Assert
    EXPECT_TRUE(lowered);
    EXPECT_NEAR(controller.getJumpStep(), 100, EPSILON);
    assertVector(camera.getPosition(), 0, 0, 900);
    assertVector(camera.getFocusedPosition(), 0, 10, 900);
    EXPECT_NEAR(camera.getNearPlaneDistance(), 100, EPSILON);
    EXPECT_NEAR(camera.getFarPlaneDistance(), 110000, EPSILON);

    // Action
    bool raised = controller.processMouseWheelEvent(wheel(3));
    bool still = controller.processMouseWheelEvent(wheel(0));

    // Assert
    EXPECT_TRUE(raised);
    EXPECT_FALSE(still);
    assertVector(camera.getPosition(), 0, 0, 1000);
    EXPECT_NEAR(camera.getNearPlaneDistance(), 90, EPSILON);
    EXPECT_NEAR(camera.getFarPlaneDistance(), 99000, EPSILON);
}

TEST(CameraControllerGoogleEarthTest, given_heightsAtTheLimitsOrUnderground_when_stepping_then_cameraStays)
{
    // 1. Arrange
    const double heights[] = {12.5, 9.5e23, 0, -5};
    const int clicks[] = {-1, 1, -1, 1};

    for ( int i = 0; i < (int)(sizeof(heights) / sizeof(heights[0])); i++ ) {
        Camera camera = cameraAt(heights[i]);
        CameraControllerGoogleEarth controller(&camera);

        // Action
        bool moved = controller.processMouseWheelEvent(wheel(clicks[i]));

        // Assert
        EXPECT_FALSE(moved);
        EXPECT_EQ(camera.getPosition().z(), heights[i]);
        EXPECT_EQ(camera.getNearPlaneDistance(), 0.05);
    }

    // Action
    Camera camera = cameraAt(13);
    bool lowered = CameraControllerGoogleEarth(&camera).processKeyPressedEvent(key(KeyEvent::KEY_z));

    // Assert
    EXPECT_TRUE(lowered);
    EXPECT_NEAR(camera.getPosition().z(), CameraControllerGoogleEarth::MINIMUM_HEIGHT, EPSILON);
}

TEST(CameraControllerGoogleEarthTest, given_heightAndAxisKeys_when_pressed_then_moveByTheLastHeightStep)
{
    // 1. Arrange
    Camera camera = cameraAt(1000);
    CameraControllerGoogleEarth controller(&camera);

    // Action
    double initialStep = controller.getJumpStep();
    bool lowered = controller.processKeyPressedEvent(key(KeyEvent::KEY_z));
    bool movedX = controller.processKeyPressedEvent(key(KeyEvent::KEY_x));
    bool movedY = controller.processKeyPressedEvent(key(KeyEvent::KEY_Y));

    // Assert
    EXPECT_EQ(initialStep, 1.0e-17);
    EXPECT_TRUE(lowered);
    EXPECT_TRUE(movedX);
    EXPECT_TRUE(movedY);
    assertVector(camera.getPosition(), -100, 100, 900);
    assertVector(camera.getFocusedPosition(), -100, 110, 900);

    // Action
    controller.processKeyPressedEvent(key(KeyEvent::KEY_X));
    controller.processKeyPressedEvent(key(KeyEvent::KEY_y));
    bool raised = controller.processKeyPressedEvent(key(KeyEvent::KEY_Z));

    // Assert
    EXPECT_TRUE(raised);
    assertVector(camera.getPosition(), 0, 0, 1000);
    assertVector(camera.getFocusedPosition(), 0, 10, 1000);
}

TEST(CameraControllerGoogleEarthTest, given_planeViewVolumeAndTurnKeys_when_pressed_then_changeTheCamera)
{
    // 1. Arrange
    Camera camera = cameraAt(1000);
    CameraControllerGoogleEarth controller(&camera);
    double s = std::sin(java::Math::toRadians(5));
    double c = std::cos(java::Math::toRadians(5));

    // Action / Assert
    EXPECT_TRUE(controller.processKeyPressedEvent(key(KeyEvent::KEY_N)));
    EXPECT_NEAR(camera.getNearPlaneDistance(), 0.55, EPSILON);
    controller.processKeyPressedEvent(key(KeyEvent::KEY_n));
    EXPECT_NEAR(camera.getNearPlaneDistance(), 0.05, EPSILON);
    controller.processKeyPressedEvent(key(KeyEvent::KEY_F));
    EXPECT_NEAR(camera.getFarPlaneDistance(), 100.5, EPSILON);
    controller.processKeyPressedEvent(key(KeyEvent::KEY_f));
    EXPECT_NEAR(camera.getFarPlaneDistance(), 100, EPSILON);
    EXPECT_TRUE(controller.processKeyPressedEvent(key(KeyEvent::KEY_A)));
    EXPECT_NEAR(camera.getFov(), 65, EPSILON);
    EXPECT_TRUE(controller.processKeyPressedEvent(key(KeyEvent::KEY_p)));
    EXPECT_EQ(camera.getProjectionMode(), static_cast<int>(Camera::PROJECTION_MODE_ORTHOGONAL));

    EXPECT_TRUE(controller.processKeyPressedEvent(key(KeyEvent::KEY_RIGHT)));
    assertVector(camera.getFront(), s, c, 0);
    controller.processKeyPressedEvent(key(KeyEvent::KEY_LEFT));
    EXPECT_TRUE(controller.processKeyPressedEvent(key(KeyEvent::KEY_DOWN)));
    assertVector(camera.getFront(), 0, c, s);
    controller.processKeyPressedEvent(key(KeyEvent::KEY_UP));
    EXPECT_TRUE(controller.processKeyPressedEvent(key(KeyEvent::KEY_s)));
    assertVector(camera.getFront(), 0, 1, 0);
    EXPECT_NEAR(camera.getUp().z(), c, EPSILON);
    controller.processKeyPressedEvent(key(KeyEvent::KEY_S));
    assertVector(camera.getUp(), 0, 0, 1);
    assertVector(camera.getPosition(), 0, 0, 1000);

    EXPECT_FALSE(controller.processKeyPressedEvent(key(KeyEvent::KEY_i)));
    EXPECT_FALSE(controller.processKeyPressedEvent(key(KeyEvent::KEY_F1)));
    EXPECT_FALSE(controller.processKeyReleasedEvent(key(KeyEvent::KEY_z)));
}

TEST(CameraControllerGoogleEarthTest, given_cameraLookingDown_when_dragging_then_groundFollowsTheMouseAndDragBackReturns)
{
    // 1. Arrange
    Camera camera;
    camera.setPosition(Vector3Dd(0, 0, 100));
    camera.setFocusedPositionMaintainingOrthogonality(Vector3Dd(0, 0, 0));
    CameraControllerGoogleEarth controller(&camera);
    controller.processMousePressedEvent(mouse(160, 160, MouseEvent::BUTTON1_DOWN_MASK));

    // Action
    bool dragged = controller.processMouseDraggedEvent(
        mouse(170, 165, MouseEvent::BUTTON1_DOWN_MASK));
    Vector3Dd moved = camera.getPosition();

    // Assert
    EXPECT_TRUE(dragged);
    EXPECT_EQ(moved.z(), 100);
    EXPECT_GT(std::hypot(moved.x(), moved.y()), 1);

    // Action
    controller.processMouseDraggedEvent(mouse(160, 160, MouseEvent::BUTTON1_DOWN_MASK));

    // Assert
    assertVector(camera.getPosition(), 0, 0, 100);
}

TEST(CameraControllerGoogleEarthTest, given_pixelAboveTheHorizon_when_dragging_then_cameraStays)
{
    // 1. Arrange
    Camera camera;
    CameraControllerGoogleEarth controller(&camera);

    // Action
    bool pressed = controller.processMousePressedEvent(mouse(160, 0, 0));
    bool dragged = controller.processMouseDraggedEvent(mouse(160, 10, 0));
    bool released = controller.processMouseReleasedEvent(mouse(160, 10, 0));
    bool clicked = controller.processMouseClickedEvent(mouse(160, 10, 0));
    bool moved = controller.processMouseMovedEvent(mouse(160, 20, 0));

    // Assert
    EXPECT_FALSE(pressed);
    EXPECT_FALSE(dragged);
    EXPECT_FALSE(released);
    EXPECT_FALSE(clicked);
    EXPECT_FALSE(moved);
    assertVector(camera.getPosition(), 0, -5, 1);
}

TEST(CameraControllerGoogleEarthTest, given_zoomInAndOut_when_called_then_moveWithinTheLimitsAndFitPlanes)
{
    // 1. Arrange
    Camera camera = cameraAt(1000);
    CameraControllerGoogleEarth controller(&camera);

    // Action
    controller.zoomIn(500);
    controller.zoomIn(490);

    // Assert
    assertVector(camera.getPosition(), 0, 0, 500);
    EXPECT_NEAR(camera.getNearPlaneDistance(), 100, EPSILON);

    // Action
    controller.zoomOut(1.0e24);
    controller.zoomOut(500);

    // Assert
    assertVector(camera.getPosition(), 0, 0, 1000);
    assertVector(camera.getFocusedPosition(), 0, 10, 1000);
    EXPECT_NEAR(camera.getFarPlaneDistance(), 55000, EPSILON);

    // Action
    Camera other;
    controller.setDeltaMovement(5);
    controller.setCamera(&other);

    // Assert
    EXPECT_EQ(controller.getCamera(), &other);
    EXPECT_EQ(controller.getJumpStep(), 1.0e-17);
}
