#include <cmath>
#include <gtest/gtest.h>
#include "vsdk/toolkit/environment/camera/Camera.h"

static void placeCamera(Camera &camera, int projectionMode) {
    camera.setProjectionMode(projectionMode);
    camera.setOrthogonalZoom(0.25);
    camera.setFov(70);
    camera.updateViewportResize(600, 200);
    camera.setPosition(Vector3Dd(1, -5, 3));
    camera.setFocusedPositionMaintainingOrthogonality(Vector3Dd(2, 1, 0));
    camera.updateVectors();
}

static Vector3Dd pointOfProjector(const Camera &camera, int x, int y) {
    const Ray ray = camera.generateRay(x, y);

    return ray.getOrigin().add(ray.getDirection().multiply(8));
}

// The whole viewport is projected, also when it is much wider than higher
TEST(CameraProjectionTest, ProjectsThePointsOfAProjectorToItsPixel) {
    // 1. Arrange
    const int modes[] = {Camera::PROJECTION_MODE_ORTHOGONAL, Camera::PROJECTION_MODE_PERSPECTIVE};
    const int pixels[][2] = {
        {1, 0}, {599, 198}, {300, 100}, {599, 50}, {-30, 50}, {650, 50}, {50, -30}, {50, 250}};

    for ( int mode = 0; mode < 2; mode++ ) {
        Camera camera;
        placeCamera(camera, modes[mode]);

        for ( int i = 0; i < 8; i++ ) {
            const Vector3Dd point = pointOfProjector(camera, pixels[i][0], pixels[i][1]);
            Vector3Dd projected;

            // Action
            const bool visible = camera.projectPointUsingRayMethod(point, &projected);

            // Assert
            // The projector of a pixel passes by its lower border
            EXPECT_TRUE(visible);
            EXPECT_NEAR(pixels[i][0], projected.x(), 1.0e-6);
            EXPECT_NEAR(pixels[i][1] + 1, projected.y(), 1.0e-6);
        }
    }
}

TEST(CameraProjectionTest, DoesNotProjectThePointsBehindThePerspectiveCamera) {
    // 1. Arrange
    Camera camera;
    Vector3Dd projected;
    placeCamera(camera, Camera::PROJECTION_MODE_PERSPECTIVE);
    const Vector3Dd behind = camera.getPosition().subtract(camera.getFront().multiply(3));

    // Action
    const bool behindIsVisible = camera.projectPointUsingRayMethod(behind, &projected);
    const bool eyeIsVisible =
        camera.projectPointUsingRayMethod(camera.getPosition(), &projected);

    // Assert
    EXPECT_FALSE(behindIsVisible);
    EXPECT_FALSE(eyeIsVisible);
}

// The canonical view volume has its near plane at z = 0 and its eye at z = 1
TEST(CameraProjectionTest, NormalizesTheViewVolumeToTheCanonicalOne) {
    // 1. Arrange
    const double nearPlanes[] = {0.05, 1, 4};

    for ( int i = 0; i < 3; i++ ) {
        const double near1 = nearPlanes[i];
        Camera camera;
        camera.setPosition(Vector3Dd(0, 0, 0));
        camera.setFov(90);
        camera.setNearPlaneDistance(near1);
        camera.setFarPlaneDistance(10);
        camera.updateViewportResize(200, 100);

        // Action
        const Matrix4x4d nt = camera.getNormalizingTransformation();
        const Vector3Dd eye = nt.multiply(Vector3Dd(0, 0, 0));
        const Vector3Dd nearCorner = nt.multiply(Vector3Dd(2*near1, near1, near1));
        const Vector3Dd farCorner = nt.multiply(Vector3Dd(-20, 10, -10));

        // Assert
        EXPECT_NEAR(0.0, eye.distance(Vector3Dd(0, 0, 1)), 1.0e-9);
        EXPECT_NEAR(0.0, nearCorner.distance(Vector3Dd(1, 1, 0)), 1.0e-9);
        EXPECT_NEAR(0.0, farCorner.distance(
            Vector3Dd(-10/near1, -10/near1, 1 - 10/near1)), 1.0e-9);
    }
}
