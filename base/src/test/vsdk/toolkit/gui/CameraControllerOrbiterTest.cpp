#include <gtest/gtest.h>

#include <cmath>

#include "java/lang/Math.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/gui/CameraControllerOrbiter.h"
#include "vsdk/toolkit/gui/KeyEvent.h"
#include "vsdk/toolkit/gui/MouseEvent.h"

/**
C++ port of `java/base/src/test/vsdk/toolkit/gui/CameraControllerOrbiterTest.java`.
The keys, the drags and the wheel of the camera controller that orbits the
camera around a point of interest. The default camera is at (0, -5, 1),
looks along +y with +z up, and the point of interest is the origin; the
arrow tests move it to (0, -5, 0), where it looks at the point (opposite
arrows undo each other only for a camera that looks at the point).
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

void assertVector(const Vector3Dd& actual, double x, double y, double z)
{
    EXPECT_NEAR(actual.x(), x, EPSILON);
    EXPECT_NEAR(actual.y(), y, EPSILON);
    EXPECT_NEAR(actual.z(), z, EPSILON);
}

} // namespace

TEST(CameraControllerOrbiterTest, given_leftAndRightArrows_when_pressed_then_orbitAroundUpLookingAtThePoint)
{
    // 1. Arrange
    Camera camera;
    camera.setPosition(Vector3Dd(0, -5, 0));
    CameraControllerOrbiter controller(&camera);
    double s = std::sin(java::Math::toRadians(5));
    double c = std::cos(java::Math::toRadians(5));

    // Action
    bool left = controller.processKeyPressedEvent(key(KeyEvent::KEY_LEFT));

    // Assert
    EXPECT_TRUE(left);
    assertVector(camera.getPosition(), 5 * s, -5 * c, 0);
    assertVector(camera.getFocusedPosition(), 0, 0, 0);

    // Action
    bool right = controller.processKeyPressedEvent(key(KeyEvent::KEY_RIGHT));

    // Assert
    EXPECT_TRUE(right);
    assertVector(camera.getPosition(), 0, -5, 0);
    assertVector(controller.getPointOfInterest(), 0, 0, 0);
}

TEST(CameraControllerOrbiterTest, given_upAndDownArrows_when_pressed_then_orbitAroundLeftAxis)
{
    // 1. Arrange
    Camera camera;
    camera.setPosition(Vector3Dd(0, -5, 0));
    CameraControllerOrbiter controller(&camera);
    double s = std::sin(java::Math::toRadians(5));
    double c = std::cos(java::Math::toRadians(5));

    // Action
    bool up = controller.processKeyPressedEvent(key(KeyEvent::KEY_UP));

    // Assert
    EXPECT_TRUE(up);
    assertVector(camera.getPosition(), 0, -5 * c, -5 * s);
    assertVector(camera.getFocusedPosition(), 0, 0, 0);

    // Action
    bool down = controller.processKeyPressedEvent(key(KeyEvent::KEY_DOWN));

    // Assert
    EXPECT_TRUE(down);
    assertVector(camera.getPosition(), 0, -5, 0);
}

TEST(CameraControllerOrbiterTest, given_cameraAtThePointOfInterest_when_orbiting_then_reportsNoChange)
{
    // 1. Arrange
    Camera camera;
    CameraControllerOrbiter controller(&camera);
    controller.setPointOfInterest(camera.getPosition());
    controller.processMousePressedEvent(mouse(10, 10, 0));

    // Action
    bool byKey = controller.processKeyPressedEvent(key(KeyEvent::KEY_LEFT));
    bool drag = controller.processMouseDraggedEvent(
        mouse(15, 10, MouseEvent::BUTTON1_DOWN_MASK));

    // Assert
    EXPECT_FALSE(byKey);
    EXPECT_FALSE(drag);
    assertVector(camera.getPosition(), 0, -5, 1);
    assertVector(camera.getFront(), 0, 1, 0);
}

TEST(CameraControllerOrbiterTest, given_leftButtonDrag_when_dragging_then_orbitsAgainstTheHorizontalChange)
{
    // 1. Arrange
    Camera camera;
    CameraControllerOrbiter controller(&camera);
    controller.processMousePressedEvent(mouse(10, 10, 0));

    // Action
    bool orbited = controller.processMouseDraggedEvent(
        mouse(15, 10, MouseEvent::BUTTON1_DOWN_MASK));

    // Assert
    EXPECT_TRUE(orbited);
    assertVector(camera.getPosition(), -5 * std::sin(0.05), -5 * std::cos(0.05), 1);
    assertVector(camera.getFocusedPosition(), 0, 0, 0);
}

TEST(CameraControllerOrbiterTest, given_translationKeys_when_pressed_then_movePointOfInterestToTheFocus)
{
    // 1. Arrange
    Camera camera;
    CameraControllerOrbiter controller(&camera);
    controller.setDeltaMovement(2);

    // Action
    bool moved = controller.processKeyPressedEvent(key(KeyEvent::KEY_x));
    controller.processKeyPressedEvent(key(KeyEvent::KEY_Y));
    controller.processKeyPressedEvent(key(KeyEvent::KEY_Z));

    // Assert
    EXPECT_TRUE(moved);
    EXPECT_EQ(controller.getDeltaMovement(), 2);
    assertVector(camera.getPosition(), -2, -3, 3);
    assertVector(controller.getPointOfInterest(), -2, 7, 3);

    // Action
    controller.processKeyPressedEvent(key(KeyEvent::KEY_X));
    controller.processKeyPressedEvent(key(KeyEvent::KEY_y));
    controller.processKeyPressedEvent(key(KeyEvent::KEY_z));

    // Assert
    assertVector(camera.getPosition(), 0, -5, 1);
    assertVector(controller.getPointOfInterest(), 0, 5, 1);
}

TEST(CameraControllerOrbiterTest, given_pointsOfInterest_when_setAndRead_then_areCopiesAndNullIsTheOrigin)
{
    // 1. Arrange
    Camera camera;
    CameraControllerOrbiter controller(&camera);

    // Action
    controller.setPointOfInterest(Vector3Dd(1, 2, 3));
    Vector3Dd point = controller.getPointOfInterest();
    // C++ port note: the point is a value, so there is no null point; the
    // origin is set explicitly
    controller.setPointOfInterest(Vector3Dd(0, 0, 0));

    // Assert
    assertVector(point, 1, 2, 3);
    assertVector(controller.getPointOfInterest(), 0, 0, 0);
}

TEST(CameraControllerOrbiterTest, given_rollViewVolumeAndOtherKeys_when_pressed_then_keepThePointOfInterest)
{
    // 1. Arrange
    Camera camera;
    CameraControllerOrbiter controller(&camera);

    // Action / Assert
    EXPECT_TRUE(controller.processKeyPressedEvent(key(KeyEvent::KEY_S)));
    assertVector(camera.getFront(), 0, 1, 0);
    EXPECT_NEAR(camera.getUp().z(), std::cos(java::Math::toRadians(5)), EPSILON);
    EXPECT_TRUE(controller.processKeyPressedEvent(key(KeyEvent::KEY_s)));
    assertVector(camera.getUp(), 0, 0, 1);

    EXPECT_TRUE(controller.processKeyPressedEvent(key(KeyEvent::KEY_p)));
    EXPECT_TRUE(controller.processKeyPressedEvent(key(KeyEvent::KEY_a)));
    EXPECT_NEAR(camera.getOrthogonalZoom(), 2, EPSILON);
    EXPECT_TRUE(controller.processKeyPressedEvent(key(KeyEvent::KEY_N)));
    EXPECT_NEAR(camera.getNearPlaneDistance(), 0.06, EPSILON);

    EXPECT_FALSE(controller.processKeyPressedEvent(key(KeyEvent::KEY_i)));
    EXPECT_FALSE(controller.processKeyPressedEvent(key(KeyEvent::KEY_F1)));
    EXPECT_FALSE(controller.processKeyReleasedEvent(key(KeyEvent::KEY_x)));
    assertVector(camera.getPosition(), 0, -5, 1);
    assertVector(controller.getPointOfInterest(), 0, 0, 0);
}

TEST(CameraControllerOrbiterTest, given_wheelClicks_when_rolled_then_widenOrNarrowFovAndZoom)
{
    // 1. Arrange
    Camera camera;
    CameraControllerOrbiter controller(&camera);

    // Action / Assert
    EXPECT_TRUE(controller.processMouseWheelEvent(wheel(1)));
    EXPECT_NEAR(camera.getFov(), 65, EPSILON);
    EXPECT_FALSE(controller.processMouseWheelEvent(wheel(0)));
    camera.setProjectionMode(Camera::PROJECTION_MODE_ORTHOGONAL);
    controller.processMouseWheelEvent(wheel(-2));
    EXPECT_NEAR(camera.getOrthogonalZoom(), 4, EPSILON);
}

TEST(CameraControllerOrbiterTest, given_middleAndRightButtonDrags_when_dragging_then_onlyMovingMovesThePoint)
{
    // 1. Arrange
    Camera camera;
    CameraControllerOrbiter controller(&camera);
    controller.processMousePressedEvent(mouse(10, 10, 0));

    // Action
    bool moved = controller.processMouseDraggedEvent(
        mouse(14, 13, MouseEvent::BUTTON2_DOWN_MASK));

    // Assert
    EXPECT_TRUE(moved);
    assertVector(camera.getPosition(), 0.2, -5, 0.85);
    assertVector(controller.getPointOfInterest(), 0.2, 5, 0.85);

    // Action
    bool advanced = controller.processMouseDraggedEvent(
        mouse(14, 14, MouseEvent::BUTTON3_DOWN_MASK));
    bool withoutButton = controller.processMouseDraggedEvent(mouse(20, 20, 0));

    // Assert
    EXPECT_TRUE(advanced);
    EXPECT_FALSE(withoutButton);
    assertVector(camera.getPosition(), 0.2, -5.05, 0.85);
    assertVector(controller.getPointOfInterest(), 0.2, 5, 0.85);
}

TEST(CameraControllerOrbiterTest, given_otherMouseEventsAndCamera_when_processed_then_changeNothingAndSwitchCamera)
{
    // 1. Arrange
    Camera first;
    Camera second;
    CameraControllerOrbiter controller(&first);

    // Action
    bool pressed = controller.processMousePressedEvent(mouse(1, 1, 0));
    bool released = controller.processMouseReleasedEvent(mouse(1, 1, 0));
    bool clicked = controller.processMouseClickedEvent(mouse(1, 1, 0));
    bool moved = controller.processMouseMovedEvent(mouse(2, 2, 0));
    controller.setCamera(&second);

    // Assert
    EXPECT_FALSE(pressed);
    EXPECT_FALSE(released);
    EXPECT_FALSE(clicked);
    EXPECT_FALSE(moved);
    EXPECT_EQ(controller.getCamera(), &second);
}
