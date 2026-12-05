#include <cmath>
#include <gtest/gtest.h>
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/camera/CameraRaySampler.h"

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
    const Ray ray = CameraRaySampler(camera).generateRay(x, y);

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

TEST(CameraProjectionTest, given_perspectiveCamera_when_projectingFocusedPoint_then_returnsViewportCenter) {
    // 1. Arrange
    Camera camera;
    Vector3Dd projected;

    camera.setProjectionMode(Camera::PROJECTION_MODE_PERSPECTIVE);
    camera.updateViewportResize(400, 300);
    camera.setPosition(Vector3Dd(0, -5, 0));
    camera.setFocusedPositionMaintainingOrthogonality(Vector3Dd(0, 0, 0));
    camera.updateVectors();

    // Action
    const bool visible = camera.projectPoint(Vector3Dd(0, 0, 0), &projected);

    // Assert
    EXPECT_TRUE(visible);
    EXPECT_NEAR(200.0, projected.x(), 1.0e-6);
    EXPECT_NEAR(150.0, projected.y(), 1.0e-6);
}

TEST(CameraProjectionTest, given_perspectiveCamera_when_projectingPointOutsideViewport_then_returnsNull) {
    // 1. Arrange
    Camera camera;
    Vector3Dd projected;

    camera.setProjectionMode(Camera::PROJECTION_MODE_PERSPECTIVE);
    camera.updateViewportResize(400, 300);
    camera.setPosition(Vector3Dd(0, -5, 0));
    camera.setFocusedPositionMaintainingOrthogonality(Vector3Dd(0, 0, 0));
    camera.updateVectors();

    // Action
    const bool visible = camera.projectPoint(Vector3Dd(1000, 0, 0), &projected);

    // Assert
    EXPECT_FALSE(visible);
}

// The whole viewport is projected, also when it is much wider than higher
TEST(CameraProjectionTest, given_aPointOfAProjector_when_projecting_then_returnsItsPixel) {
    // 1. Arrange
    const int modes[] = {Camera::PROJECTION_MODE_ORTHOGONAL, Camera::PROJECTION_MODE_PERSPECTIVE};
    const int pixels[][2] = {{1, 0}, {599, 198}, {300, 100}, {599, 50}};

    for ( int mode = 0; mode < 2; mode++ ) {
        Camera camera;
        placeCamera(camera, modes[mode]);

        for ( int i = 0; i < 4; i++ ) {
            const Vector3Dd point = pointOfProjector(camera, pixels[i][0], pixels[i][1]);
            Vector3Dd projected;
            Vector3Dd projectedWithRay;

            // Action
            const bool visible = camera.projectPoint(point, &projected);
            camera.projectPointUsingRayMethod(point, &projectedWithRay);

            // Assert
            // The projector of a pixel passes by its lower border
            EXPECT_TRUE(visible);
            EXPECT_NEAR(pixels[i][0], projected.x(), 1.0e-6);
            EXPECT_NEAR(pixels[i][1] + 1, projected.y(), 1.0e-6);
            EXPECT_NEAR(0.0, Vector3Dd::distance(projected, projectedWithRay), 1.0e-6);
        }
    }
}

TEST(CameraProjectionTest, given_aPointOutsideTheViewport_when_projecting_then_onlyTheRayMethodReturnsIt) {
    // 1. Arrange
    const int modes[] = {Camera::PROJECTION_MODE_ORTHOGONAL, Camera::PROJECTION_MODE_PERSPECTIVE};
    const int pixels[][2] = {{-30, 50}, {650, 50}, {50, -30}, {50, 250}};

    for ( int mode = 0; mode < 2; mode++ ) {
        Camera camera;
        placeCamera(camera, modes[mode]);

        for ( int i = 0; i < 4; i++ ) {
            const Vector3Dd point = pointOfProjector(camera, pixels[i][0], pixels[i][1]);
            Vector3Dd projected;
            Vector3Dd projectedWithRay;

            // Action
            const bool visible = camera.projectPoint(point, &projected);
            const bool visibleWithRay = camera.projectPointUsingRayMethod(point, &projectedWithRay);

            // Assert
            EXPECT_FALSE(visible);
            EXPECT_TRUE(visibleWithRay);
            EXPECT_NEAR(pixels[i][0], projectedWithRay.x(), 1.0e-6);
            EXPECT_NEAR(pixels[i][1] + 1, projectedWithRay.y(), 1.0e-6);
        }
    }
}

TEST(CameraProjectionTest, given_aPointNotInFrontOfThePerspectiveCamera_when_projecting_then_returnsNull) {
    // 1. Arrange
    Camera camera;
    Vector3Dd projected;
    placeCamera(camera, Camera::PROJECTION_MODE_PERSPECTIVE);
    const Vector3Dd behind = camera.getPosition().subtract(camera.getFront().multiply(3));

    // Action
    const bool behindIsVisible = camera.projectPoint(behind, &projected);
    const bool eyeIsVisible = camera.projectPoint(camera.getPosition(), &projected);

    // Assert
    EXPECT_FALSE(behindIsVisible);
    EXPECT_FALSE(eyeIsVisible);
}
