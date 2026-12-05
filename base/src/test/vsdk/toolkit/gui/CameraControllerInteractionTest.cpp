#include <gtest/gtest.h>

#include <cmath>

#include "java/lang/Math.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/common/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/gui/CameraControllerAquynza.h"
#include "vsdk/toolkit/gui/CameraControllerOrbiter.h"
#include "vsdk/toolkit/gui/KeyEvent.h"
#include "vsdk/toolkit/gui/MouseEvent.h"

/**
C++ port of `java/base/src/test/vsdk/toolkit/gui/CameraControllerInteractionTest.java`.
Drags and keys of the Orbiter and Aquynza camera controllers that build on
the state left by a previous event: the pressed position, the original
rotation and the point of interest.
*/

namespace {

const double EPSILON = 1.0e-12;

MouseEvent mouseEvent(int x, int y, int modifiers)
{
    MouseEvent event;
    event.setX(x);
    event.setY(y);
    event.setModifiers(modifiers);
    return event;
}

KeyEvent keyEvent(int keyCode)
{
    KeyEvent event;
    event.keycode = keyCode;
    return event;
}

Vector3Dd extractColumn(const Matrix4x4d& matrix, int column)
{
    return Vector3Dd(matrix.get(0, column), matrix.get(1, column),
        matrix.get(2, column));
}

void assertMatrixEquals(const Matrix4x4d& actual, const Matrix4x4d& expected)
{
    for ( int row = 0; row < 3; row++ ) {
        for ( int column = 0; column < 3; column++ ) {
            EXPECT_NEAR(actual.get(row, column), expected.get(row, column), EPSILON);
        }
    }
}

void assertVectorEquals(const Vector3Dd& actual, const Vector3Dd& expected)
{
    EXPECT_NEAR(actual.x(), expected.x(), EPSILON);
    EXPECT_NEAR(actual.y(), expected.y(), EPSILON);
    EXPECT_NEAR(actual.z(), expected.z(), EPSILON);
}

} // namespace

TEST(CameraControllerInteractionTest, given_orbiterSecondaryDrag_when_rotating_then_cameraKeepsOriginalBasisAndAppliesSingleDelta)
{
    // 1. Arrange
    Camera camera;
    CameraControllerOrbiter controller(&camera);
    Matrix4x4d originalRotation = camera.getRotation();
    Vector3Dd frontAxis = extractColumn(originalRotation, 0);
    Matrix4x4d expectedRotation = Matrix4x4d()
        .axisRotation(0.05, frontAxis.x(), frontAxis.y(), frontAxis.z())
        .multiply(originalRotation);

    // Action
    controller.processMousePressedEvent(mouseEvent(10, 10, 0));
    bool updated = controller.processMouseDraggedEvent(
        mouseEvent(15, 10, MouseEvent::BUTTON3_DOWN_MASK));

    // Assert
    EXPECT_TRUE(updated);
    assertMatrixEquals(camera.getRotation(), expectedRotation);
}

TEST(CameraControllerInteractionTest, given_aquynzaPrimaryDrag_when_rotating_then_cameraAppliesBothDragDeltasOverOriginalRotation)
{
    // 1. Arrange
    Camera camera;
    CameraControllerAquynza controller(&camera);
    Matrix4x4d originalRotation = camera.getRotation();
    Vector3Dd leftAxis = extractColumn(originalRotation, 1);
    Vector3Dd upAxis = extractColumn(originalRotation, 2);
    Matrix4x4d expectedRotation = Matrix4x4d()
        .axisRotation(-0.05, upAxis.x(), upAxis.y(), upAxis.z())
        .multiply(
            Matrix4x4d()
                .axisRotation(0.03, leftAxis.x(), leftAxis.y(), leftAxis.z())
                .multiply(originalRotation));

    // Action
    controller.processMousePressedEvent(mouseEvent(10, 10, 0));
    bool updated = controller.processMouseDraggedEvent(
        mouseEvent(15, 13, MouseEvent::BUTTON1_DOWN_MASK));

    // Assert
    EXPECT_TRUE(updated);
    assertMatrixEquals(camera.getRotation(), expectedRotation);
}

TEST(CameraControllerInteractionTest, given_aquynzaSecondaryAdvanceAfterPress_when_dragging_then_verticalDeltaUsesPressedYCoordinate)
{
    // 1. Arrange
    Camera camera;
    CameraControllerAquynza controller(&camera);
    Vector3Dd originalPosition = camera.getPosition();
    Vector3Dd frontAxis = extractColumn(camera.getRotation(), 0);
    Vector3Dd expectedPosition = originalPosition.subtract(
        frontAxis.multiply(0.05));

    // Action
    controller.processMousePressedEvent(mouseEvent(0, 100, 0));
    bool updated = controller.processMouseDraggedEvent(
        mouseEvent(0, 101, MouseEvent::BUTTON3_DOWN_MASK));

    // Assert
    EXPECT_TRUE(updated);
    assertVectorEquals(camera.getPosition(), expectedPosition);
}

TEST(CameraControllerInteractionTest, given_orbiterTranslation_when_orbitingAfterwards_then_usesTranslatedFocusAsPointOfInterest)
{
    // 1. Arrange
    Camera camera;
    CameraControllerOrbiter controller(&camera);
    controller.setPointOfInterest(Vector3Dd(0, 0, 0));

    // Action
    bool translated = controller.processKeyPressedEvent(keyEvent(KeyEvent::KEY_X));
    Vector3Dd translatedFocus = camera.getFocusedPosition();
    bool orbited = controller.processKeyPressedEvent(keyEvent(KeyEvent::KEY_LEFT));

    // Assert
    EXPECT_TRUE(translated);
    EXPECT_TRUE(orbited);
    assertVectorEquals(controller.getPointOfInterest(), translatedFocus);
    assertVectorEquals(camera.getFocusedPosition(), translatedFocus);
}
