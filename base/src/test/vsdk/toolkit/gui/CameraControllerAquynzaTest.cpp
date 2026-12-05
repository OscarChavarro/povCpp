#include <gtest/gtest.h>

#include <cmath>

#include "java/lang/Math.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/gui/CameraControllerAquynza.h"
#include "vsdk/toolkit/gui/KeyEvent.h"
#include "vsdk/toolkit/gui/MouseEvent.h"

/**
C++ port of `java/base/src/test/vsdk/toolkit/gui/CameraControllerAquynzaTest.java`.
The keys, the drags and the wheel of the camera controller that flies the
camera from its own point of view. The default camera is at (0, -5, 1),
looks along +y with +z up, and its focused position is 10 units ahead.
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

/**
@return the angle, in degrees, between two unit vectors
*/
double degreesBetween(const Vector3Dd& a, const Vector3Dd& b)
{
    double cosine = java::Math::max(-1.0, java::Math::min(1.0, a.dotProduct(b)));
    return java::Math::toDegrees(std::acos(cosine));
}

} // namespace

TEST(CameraControllerAquynzaTest, given_leftAndRightArrows_when_pressed_then_turnAroundUpAndUndoEachOther)
{
    // 1. Arrange
    Camera camera;
    CameraControllerAquynza controller(&camera);
    double s = std::sin(java::Math::toRadians(5));
    double c = std::cos(java::Math::toRadians(5));

    // Action
    bool left = controller.processKeyPressedEvent(key(KeyEvent::KEY_LEFT));

    // Assert
    EXPECT_TRUE(left);
    assertVector(camera.getFront(), -s, c, 0);
    assertVector(camera.getPosition(), 0, -5, 1);
    assertVector(camera.getFocusedPosition(), -10 * s, -5 + 10 * c, 1);

    // Action
    bool right = controller.processKeyPressedEvent(key(KeyEvent::KEY_RIGHT));

    // Assert
    EXPECT_TRUE(right);
    assertVector(camera.getFront(), 0, 1, 0);
    assertVector(camera.getUp(), 0, 0, 1);
}

TEST(CameraControllerAquynzaTest, given_upAndDownArrows_when_pressedManyTimes_then_pitchStopsLookingStraightDownOrUp)
{
    // 1. Arrange
    Camera camera;
    CameraControllerAquynza controller(&camera);

    // Action
    bool up = controller.processKeyPressedEvent(key(KeyEvent::KEY_UP));

    // Assert
    EXPECT_TRUE(up);
    EXPECT_NEAR(degreesBetween(camera.getFront(), Vector3Dd(0, 1, 0)), 5, EPSILON);
    EXPECT_LT(camera.getFront().z(), 0);

    // Action
    for ( int i = 0; i < 30; i++ ) {
        controller.processKeyPressedEvent(key(KeyEvent::KEY_UP));
    }

    // Assert
    assertVector(camera.getFront(), 0, 0, -1);

    // Action
    for ( int i = 0; i < 60; i++ ) {
        controller.processKeyPressedEvent(key(KeyEvent::KEY_DOWN));
    }

    // Assert
    EXPECT_NEAR(camera.getFront().z(), 1, EPSILON);
}

TEST(CameraControllerAquynzaTest, given_fieldsOfView_when_turning_then_narrowerFieldsTurnSmallerAngles)
{
    // 1. Arrange
    const double fovs[] = {100, 60, 20, 10, 3};
    const double degrees[] = {10, 5, 2.5, 1, 0.1};

    for ( int i = 0; i < (int)(sizeof(fovs) / sizeof(fovs[0])); i++ ) {
        Camera camera;
        camera.setFov(fovs[i]);
        CameraControllerAquynza controller(&camera);

        // Action
        controller.processKeyPressedEvent(key(KeyEvent::KEY_LEFT));

        // Assert
        EXPECT_NEAR(degreesBetween(camera.getFront(), Vector3Dd(0, 1, 0)), degrees[i], 1.0e-6);
    }
}

TEST(CameraControllerAquynzaTest, given_rollKeys_when_pressed_then_rollAroundFrontAndUndoEachOther)
{
    // 1. Arrange
    Camera camera;
    CameraControllerAquynza controller(&camera);

    // Action
    bool rolled = controller.processKeyPressedEvent(key(KeyEvent::KEY_S));

    // Assert
    EXPECT_TRUE(rolled);
    assertVector(camera.getFront(), 0, 1, 0);
    EXPECT_NEAR(degreesBetween(camera.getUp(), Vector3Dd(0, 0, 1)), 5, 1.0e-6);

    // Action
    controller.processKeyPressedEvent(key(KeyEvent::KEY_s));

    // Assert
    assertVector(camera.getUp(), 0, 0, 1);
}

TEST(CameraControllerAquynzaTest, given_translationKeys_when_pressed_then_moveEyeAndFocusByTheDeltaMovement)
{
    // 1. Arrange
    Camera camera;
    CameraControllerAquynza controller(&camera);
    controller.setDeltaMovement(2);
    const int keys[] = {KeyEvent::KEY_x, KeyEvent::KEY_Y, KeyEvent::KEY_z};

    // Action
    for ( int i = 0; i < (int)(sizeof(keys) / sizeof(keys[0])); i++ ) {
        EXPECT_TRUE(controller.processKeyPressedEvent(key(keys[i])));
    }

    // Assert
    EXPECT_EQ(controller.getDeltaMovement(), 2);
    assertVector(camera.getPosition(), -2, -3, -1);
    assertVector(camera.getFocusedPosition(), -2, 7, -1);
    assertVector(camera.getFront(), 0, 1, 0);

    // Action
    controller.processKeyPressedEvent(key(KeyEvent::KEY_X));
    controller.processKeyPressedEvent(key(KeyEvent::KEY_y));
    controller.processKeyPressedEvent(key(KeyEvent::KEY_Z));

    // Assert
    assertVector(camera.getPosition(), 0, -5, 1);
    assertVector(camera.getFocusedPosition(), 0, 5, 1);
}

TEST(CameraControllerAquynzaTest, given_viewVolumeKeys_when_pressed_then_changeFovZoomPlanesAndProjection)
{
    // 1. Arrange
    Camera camera;
    CameraControllerAquynza controller(&camera);

    // Action / Assert
    EXPECT_TRUE(controller.processKeyPressedEvent(key(KeyEvent::KEY_A)));
    EXPECT_NEAR(camera.getFov(), 65, EPSILON);
    controller.processKeyPressedEvent(key(KeyEvent::KEY_a));
    EXPECT_NEAR(camera.getFov(), 60, EPSILON);
    camera.setFov(1);
    controller.processKeyPressedEvent(key(KeyEvent::KEY_a));
    EXPECT_NEAR(camera.getFov(), 0.9, EPSILON);
    controller.processKeyPressedEvent(key(KeyEvent::KEY_A));
    EXPECT_NEAR(camera.getFov(), 1.9, EPSILON);
    camera.setFov(175);
    controller.processKeyPressedEvent(key(KeyEvent::KEY_A));
    EXPECT_NEAR(camera.getFov(), 175, EPSILON);

    controller.processKeyPressedEvent(key(KeyEvent::KEY_p));
    EXPECT_EQ(camera.getProjectionMode(), static_cast<int>(Camera::PROJECTION_MODE_ORTHOGONAL));
    controller.processKeyPressedEvent(key(KeyEvent::KEY_A));
    EXPECT_NEAR(camera.getOrthogonalZoom(), 0.5, EPSILON);
    controller.processKeyPressedEvent(key(KeyEvent::KEY_a));
    controller.processKeyPressedEvent(key(KeyEvent::KEY_a));
    EXPECT_NEAR(camera.getOrthogonalZoom(), 2, EPSILON);
    EXPECT_NEAR(camera.getFov(), 175, EPSILON);
    controller.processKeyPressedEvent(key(KeyEvent::KEY_p));
    EXPECT_EQ(camera.getProjectionMode(), static_cast<int>(Camera::PROJECTION_MODE_PERSPECTIVE));

    controller.processKeyPressedEvent(key(KeyEvent::KEY_N));
    EXPECT_NEAR(camera.getNearPlaneDistance(), 0.06, EPSILON);
    controller.processKeyPressedEvent(key(KeyEvent::KEY_n));
    EXPECT_NEAR(camera.getNearPlaneDistance(), 0.05, EPSILON);
    controller.processKeyPressedEvent(key(KeyEvent::KEY_F));
    EXPECT_NEAR(camera.getFarPlaneDistance(), 200, EPSILON);
    controller.processKeyPressedEvent(key(KeyEvent::KEY_f));
    EXPECT_NEAR(camera.getFarPlaneDistance(), 100, EPSILON);
    assertVector(camera.getPosition(), 0, -5, 1);
    assertVector(camera.getFront(), 0, 1, 0);
}

TEST(CameraControllerAquynzaTest, given_planeDistances_when_steppedFartherAndCloser_then_followOrdersOfMagnitudeWithinLimits)
{
    // 1. Arrange
    Camera camera;
    CameraControllerAquynza controller(&camera);
    const double distances[] = {0.0005, 0.005, 0.05, 0.5, 5, 50, 500, 5000,
        50000, 500000, 5000000, 20000000};
    const double farther[] = {0.0006, 0.006, 0.06, 0.6, 6, 60, 600, 6000,
        60000, 600000, 10000000, 10000000};
    const double closer[] = {0.0004, 0.004, 0.04, 0.4, 4, 40, 400, 4000,
        40000, 400000, 4000000, 10000000};

    for ( int i = 0; i < (int)(sizeof(distances) / sizeof(distances[0])); i++ ) {
        // Action
        camera.setNearPlaneDistance(distances[i]);
        controller.processKeyPressedEvent(key(KeyEvent::KEY_N));
        double nearFarther = camera.getNearPlaneDistance();
        camera.setFarPlaneDistance(distances[i]);
        controller.processKeyPressedEvent(key(KeyEvent::KEY_f));
        double farCloser = camera.getFarPlaneDistance();

        // Assert
        EXPECT_NEAR(nearFarther, farther[i], 1.0e-9);
        EXPECT_NEAR(farCloser, closer[i], 1.0e-9);
    }

    // Action
    camera.setNearPlaneDistance(0.0001);
    controller.processKeyPressedEvent(key(KeyEvent::KEY_n));

    // Assert
    EXPECT_NEAR(camera.getNearPlaneDistance(), 0.0001, 1.0e-12);
}

TEST(CameraControllerAquynzaTest, given_queryReleaseAndOtherKeys_when_processed_then_reportNoChange)
{
    // 1. Arrange
    Camera camera;
    CameraControllerAquynza controller(&camera);
    const java::String before = camera.toString();

    // Action
    bool query = controller.processKeyPressedEvent(key(KeyEvent::KEY_i));
    bool other = controller.processKeyPressedEvent(key(KeyEvent::KEY_F1));
    bool released = controller.processKeyReleasedEvent(key(KeyEvent::KEY_x));

    // Assert
    EXPECT_FALSE(query);
    EXPECT_FALSE(other);
    EXPECT_FALSE(released);
    EXPECT_STREQ(camera.toString().c_str(), before.c_str());
}

TEST(CameraControllerAquynzaTest, given_wheelClicks_when_rolled_then_widenOrNarrowFovAndZoom)
{
    // 1. Arrange
    Camera camera;
    CameraControllerAquynza controller(&camera);

    // Action / Assert
    EXPECT_TRUE(controller.processMouseWheelEvent(wheel(2)));
    EXPECT_NEAR(camera.getFov(), 70, EPSILON);
    controller.processMouseWheelEvent(wheel(-3));
    EXPECT_NEAR(camera.getFov(), 55, EPSILON);
    EXPECT_FALSE(controller.processMouseWheelEvent(wheel(0)));

    camera.setProjectionMode(Camera::PROJECTION_MODE_ORTHOGONAL);
    controller.processMouseWheelEvent(wheel(2));
    EXPECT_NEAR(camera.getOrthogonalZoom(), 0.25, EPSILON);
    controller.processMouseWheelEvent(wheel(-2));
    EXPECT_NEAR(camera.getOrthogonalZoom(), 1, EPSILON);
    EXPECT_NEAR(camera.getFov(), 55, EPSILON);
}

TEST(CameraControllerAquynzaTest, given_middleButtonDrag_when_dragging_then_movesSidewaysAndUpWithClampedDeltas)
{
    // 1. Arrange
    Camera camera;
    CameraControllerAquynza controller(&camera);
    controller.processMousePressedEvent(mouse(10, 10, 0));

    // Action
    bool moved = controller.processMouseDraggedEvent(
        mouse(14, 13, MouseEvent::BUTTON2_DOWN_MASK));

    // Assert
    EXPECT_TRUE(moved);
    assertVector(camera.getPosition(), 0.2, -5, 0.85);
    assertVector(camera.getFocusedPosition(), 0.2, 5, 0.85);

    // Action
    controller.processMouseDraggedEvent(
        mouse(114, 13, MouseEvent::BUTTON2_DOWN_MASK));

    // Assert
    assertVector(camera.getPosition(), 0.45, -5, 0.85);
}

TEST(CameraControllerAquynzaTest, given_dragWithoutButtonsAndOtherMouseEvents_when_processed_then_changeNothing)
{
    // 1. Arrange
    Camera camera;
    CameraControllerAquynza controller(&camera);
    const java::String before = camera.toString();

    // Action
    bool pressed = controller.processMousePressedEvent(mouse(10, 10, 0));
    bool dragged = controller.processMouseDraggedEvent(mouse(15, 15, 0));
    bool released = controller.processMouseReleasedEvent(mouse(15, 15, 0));
    bool clicked = controller.processMouseClickedEvent(mouse(15, 15, 0));
    bool moved = controller.processMouseMovedEvent(mouse(20, 20, 0));

    // Assert
    EXPECT_FALSE(pressed);
    EXPECT_FALSE(dragged);
    EXPECT_FALSE(released);
    EXPECT_FALSE(clicked);
    EXPECT_FALSE(moved);
    EXPECT_STREQ(camera.toString().c_str(), before.c_str());
}

TEST(CameraControllerAquynzaTest, given_otherCamera_when_set_then_controlsIt)
{
    // 1. Arrange
    Camera first;
    Camera second;
    CameraControllerAquynza controller(&first);

    // Action
    controller.setCamera(&second);
    controller.processKeyPressedEvent(key(KeyEvent::KEY_X));

    // Assert
    EXPECT_EQ(controller.getCamera(), &second);
    assertVector(second.getPosition(), 0.25, -5, 1);
    assertVector(first.getPosition(), 0, -5, 1);
}
