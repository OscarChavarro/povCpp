#include <gtest/gtest.h>

#include <cmath>

#include "java/lang/Math.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/gui/CameraControllerBlender.h"
#include "vsdk/toolkit/gui/KeyEvent.h"
#include "vsdk/toolkit/gui/MouseEvent.h"

/**
C++ port of `java/base/src/test/vsdk/toolkit/gui/CameraControllerBlenderTest.java`.
The numeric keypad of the camera controller in the style of Blender. The
default camera is at (0, -5, 1), looks along +y with +z up and -x left.
*/

namespace {

const double EPSILON = 1.0e-9;

KeyEvent key(int keycode, int modifierMask)
{
    KeyEvent event;
    event.keycode = keycode;
    event.modifierMask = modifierMask;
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

void assertVector(const Vector3Dd& actual, double x, double y, double z)
{
    EXPECT_NEAR(actual.x(), x, EPSILON);
    EXPECT_NEAR(actual.y(), y, EPSILON);
    EXPECT_NEAR(actual.z(), z, EPSILON);
}

} // namespace

TEST(CameraControllerBlenderTest, given_keys4And6_when_pressed_then_turnCameraAndPositionAroundZ)
{
    // 1. Arrange
    Camera camera;
    CameraControllerBlender controller(&camera);
    double s = std::sin(java::Math::toRadians(5));
    double c = std::cos(java::Math::toRadians(5));

    // Action
    bool turned = controller.processKeyPressedEvent(key(KeyEvent::KEY_NUM4, 0));

    // Assert
    EXPECT_TRUE(turned);
    assertVector(camera.getPosition(), -5 * s, -5 * c, 1);
    assertVector(camera.getFront(), s, c, 0);
    EXPECT_NEAR(camera.getOrthogonalZoom(), 1 / std::sqrt(26), EPSILON);

    // Action
    controller.processKeyPressedEvent(key(KeyEvent::KEY_NUM6, 0));

    // Assert
    assertVector(camera.getPosition(), 0, -5, 1);
    assertVector(camera.getFront(), 0, 1, 0);
}

TEST(CameraControllerBlenderTest, given_keys8And2_when_pressed_then_turnAroundTheLeftAxis)
{
    // 1. Arrange
    Camera camera;
    CameraControllerBlender controller(&camera);
    double s = std::sin(java::Math::toRadians(5));
    double c = std::cos(java::Math::toRadians(5));

    // Action
    bool turned = controller.processKeyPressedEvent(key(KeyEvent::KEY_NUM8, 0));

    // Assert
    EXPECT_TRUE(turned);
    assertVector(camera.getPosition(), 0, -5 * c + s, 5 * s + c);
    assertVector(camera.getFront(), 0, c, -s);

    // Action
    controller.processKeyPressedEvent(key(KeyEvent::KEY_NUM2, 0));

    // Assert
    assertVector(camera.getPosition(), 0, -5, 1);
    assertVector(camera.getFront(), 0, 1, 0);
}

TEST(CameraControllerBlenderTest, given_controlAndArrowKeys_when_pressed_then_moveAlongLeftAndUpAxes)
{
    // 1. Arrange
    Camera camera;
    CameraControllerBlender controller(&camera);
    int control = KeyEvent::MASK_CTRL;

    // Action
    bool moved = controller.processKeyPressedEvent(key(KeyEvent::KEY_NUM4, control));
    controller.processKeyPressedEvent(key(KeyEvent::KEY_NUM8, control));

    // Assert
    EXPECT_TRUE(moved);
    assertVector(camera.getPosition(), -100, -5, 101);
    assertVector(camera.getFocusedPosition(), -100, 5, 101);
    assertVector(camera.getFront(), 0, 1, 0);
    EXPECT_NEAR(camera.getOrthogonalZoom(), 1 / camera.getPosition().length(), EPSILON);

    // Action
    controller.processKeyPressedEvent(key(KeyEvent::KEY_NUM6, control));
    controller.processKeyPressedEvent(key(KeyEvent::KEY_NUM2, control));

    // Assert
    assertVector(camera.getPosition(), 0, -5, 1);
    assertVector(camera.getFocusedPosition(), 0, 5, 1);
}

TEST(CameraControllerBlenderTest, given_plusMinusOneAndFive_when_pressed_then_advanceResetAndSwitchProjection)
{
    // 1. Arrange
    Camera camera;
    CameraControllerBlender controller(&camera);

    // Action
    bool advanced = controller.processKeyPressedEvent(key(KeyEvent::KEY_NUMPLUS, 0));

    // Assert
    EXPECT_TRUE(advanced);
    assertVector(camera.getPosition(), 0, 95, 1);
    assertVector(camera.getFocusedPosition(), 0, 105, 1);

    // Action
    controller.processKeyPressedEvent(key(KeyEvent::KEY_NUMMINUS, 0));
    controller.processKeyPressedEvent(key(KeyEvent::KEY_NUM4, 0));
    bool reset = controller.processKeyPressedEvent(key(KeyEvent::KEY_NUM1, 0));

    // Assert
    EXPECT_TRUE(reset);
    assertVector(camera.getFront(), 1, 0, 0);
    assertVector(camera.getLeft(), 0, 1, 0);
    assertVector(camera.getUp(), 0, 0, 1);

    // Action
    bool switched = controller.processKeyPressedEvent(key(KeyEvent::KEY_NUM5, 0));

    // Assert
    EXPECT_TRUE(switched);
    EXPECT_EQ(camera.getProjectionMode(), static_cast<int>(Camera::PROJECTION_MODE_ORTHOGONAL));
    controller.processKeyPressedEvent(key(KeyEvent::KEY_NUM5, 0));
    EXPECT_EQ(camera.getProjectionMode(), static_cast<int>(Camera::PROJECTION_MODE_PERSPECTIVE));
}

TEST(CameraControllerBlenderTest, given_cameraNearTheOrigin_when_aKeyIsPressed_then_orthogonalZoomIsTen)
{
    // 1. Arrange
    Camera camera;
    camera.setPosition(Vector3Dd(0, 0, 0.05));
    CameraControllerBlender controller(&camera);

    // Action
    controller.processKeyPressedEvent(key(KeyEvent::KEY_NUM5, 0));

    // Assert
    EXPECT_NEAR(camera.getOrthogonalZoom(), 10, EPSILON);
}

TEST(CameraControllerBlenderTest, given_otherKeysAndMouseEvents_when_processed_then_changeNothing)
{
    // 1. Arrange
    Camera camera;
    CameraControllerBlender controller(&camera);
    const java::String before = camera.toString();
    MouseEvent wheel = mouse(0, 0, 0);
    wheel.setClicks(1);

    // Action
    controller.setDeltaMovement(3);
    const bool results[] = {
        controller.processKeyPressedEvent(key(KeyEvent::KEY_X, 0)),
        controller.processKeyPressedEvent(key(KeyEvent::KEY_x, 0)),
        controller.processKeyPressedEvent(key(KeyEvent::KEY_N, 0)),
        controller.processKeyReleasedEvent(key(KeyEvent::KEY_NUM4, 0)),
        controller.processMousePressedEvent(mouse(1, 1, 0)),
        controller.processMouseReleasedEvent(mouse(1, 1, 0)),
        controller.processMouseClickedEvent(mouse(1, 1, 0)),
        controller.processMouseMovedEvent(mouse(2, 2, 0)),
        controller.processMouseDraggedEvent(mouse(3, 3, MouseEvent::BUTTON1_DOWN_MASK)),
        controller.processMouseWheelEvent(wheel)};

    // Assert
    for ( int i = 0; i < (int)(sizeof(results) / sizeof(results[0])); i++ ) {
        EXPECT_FALSE(results[i]);
    }
    EXPECT_STREQ(camera.toString().c_str(), before.c_str());
    EXPECT_EQ(controller.getCamera(), &camera);

    // Action
    Camera other;
    controller.setCamera(&other);

    // Assert
    EXPECT_EQ(controller.getCamera(), &other);
}
