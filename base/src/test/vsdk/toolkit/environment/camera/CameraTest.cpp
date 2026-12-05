#include <cmath>
#include <gtest/gtest.h>
#include "vsdk/toolkit/environment/camera/Camera.h"

static const double EPSILON = 1.0e-12;

// The frame is orthonormal, and up x front is left
static void expectFrame(const Camera &camera) {
    const Vector3Dd up = camera.getUp();
    const Vector3Dd front = camera.getFront();
    const Vector3Dd left = camera.getLeft();

    EXPECT_NEAR(up.length(), 1.0, EPSILON);
    EXPECT_NEAR(front.length(), 1.0, EPSILON);
    EXPECT_NEAR(up.dotProduct(front), 0.0, EPSILON);
    EXPECT_NEAR(up.crossProduct(front).distance(left), 0.0, EPSILON);
}

// NaN and infinite values do not pass this comparison
static void expectFinite(const Matrix4x4d &matrix) {
    int i;
    int j;

    for ( i = 0; i < 4; i++ ) {
        for ( j = 0; j < 4; j++ ) {
            EXPECT_LT(fabs(matrix.get(i, j)), 1.0e300);
        }
    }
}

TEST(CameraTest, FrameIsOrthonormalForAnyFocusedPosition) {
    // 1. Arrange
    const double positions[][3] = {
        {0, 0, 5}, {0, 0, -5}, {3, 0, 0}, {0, -2, 0}, {1, 2, 3}, {1.0e-9, 0, 4}};
    int k;

    for ( k = 0; k < 6; k++ ) {
        const Vector3Dd focused(positions[k][0], positions[k][1], positions[k][2]);
        Camera camera;
        camera.setPosition(Vector3Dd(0, 0, 0));
        camera.setUpDirect(Vector3Dd(0, 0, 1));

        // Action
        camera.setFocusedPositionMaintainingOrthogonality(focused);

        // Assert
        expectFrame(camera);
        EXPECT_NEAR(camera.getFront().distance(focused.normalized()), 0.0, EPSILON);
    }
}

// The new vector is a hint, which is made orthogonal to the front direction
TEST(CameraTest, FrameIsOrthonormalForAnyUpHint) {
    // 1. Arrange
    const double hints[][3] = {{0, 0, 1}, {1, 1, 1}, {0, 5, 0}, {0, -5, 0}, {-3, 1, 0}};
    int k;

    for ( k = 0; k < 5; k++ ) {
        const Vector3Dd hint(hints[k][0], hints[k][1], hints[k][2]);
        Camera camera;
        camera.setPosition(Vector3Dd(0, 0, 0));
        camera.setFocusedPositionMaintainingOrthogonality(Vector3Dd(0, 2, 0));

        // Action
        camera.setUpMaintainingOrthogonality(hint);

        // Assert
        expectFrame(camera);
        EXPECT_GE(camera.getUp().dotProduct(hint), -EPSILON);
    }
}

TEST(CameraTest, UpdateVectorsRepairsParallelVectors) {
    // 1. Arrange
    Camera camera;
    camera.setPosition(Vector3Dd(0, 0, 0));
    camera.setFocusedPositionDirect(Vector3Dd(0, 0, 1));
    camera.setUpDirect(Vector3Dd(0, 0, -3));

    // Action
    camera.updateVectors();

    // Assert
    expectFrame(camera);
    expectFinite(camera.calculateProjectionMatrix());
    expectFinite(camera.getNormalizingTransformation());
}

// As in a window that is minimized
TEST(CameraTest, EmptyViewportGivesFiniteValues) {
    // 1. Arrange
    const int sizes[][2] = {{0, 0}, {0, 100}, {100, 0}};
    int k;

    for ( k = 0; k < 3; k++ ) {
        Camera camera;
        camera.updateViewportResize(sizes[k][0], sizes[k][1]);

        // Action
        camera.updateVectors();

        // Assert
        expectFinite(camera.getNormalizingTransformation());
        EXPECT_GT(camera.getRightWithScale().length(), 0.0);
        EXPECT_LT(camera.getRightWithScale().length(), 1.0e300);
    }
}
