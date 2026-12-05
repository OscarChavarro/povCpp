#include <cmath>
#include <gtest/gtest.h>
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/camera/CameraRaySampler.h"
#include "vsdk/toolkit/environment/camera/CameraSnapshot.h"

static const double PI = 3.14159265358979323846;

static void placeCamera(Camera &camera, int projectionMode) {
    camera.setProjectionMode(projectionMode);
    camera.setOrthogonalZoom(0.25);
    camera.setFov(70);
    camera.updateViewportResize(600, 200);
    camera.setPosition(Vector3Dd(1, -5, 3));
    camera.setFocusedPositionMaintainingOrthogonality(Vector3Dd(2, 1, 0));
    camera.updateVectors();
}

static void expectSameVector(const Vector3Dd &a, const Vector3Dd &b, double tolerance) {
    EXPECT_NEAR(a.x(), b.x(), tolerance);
    EXPECT_NEAR(a.y(), b.y(), tolerance);
    EXPECT_NEAR(a.z(), b.z(), tolerance);
}

// The integer position is the lower left corner of the pixel
TEST(CameraRaySamplerTest, IntegerPixelIsTheLowerLeftCornerOfThePixel) {
    // 1. Arrange
    const int modes[] = {Camera::PROJECTION_MODE_ORTHOGONAL, Camera::PROJECTION_MODE_PERSPECTIVE};

    for ( int mode = 0; mode < 2; mode++ ) {
        Camera camera;
        placeCamera(camera, modes[mode]);
        const CameraRaySampler sampler(camera);

        // 2. Act
        const Ray corner = sampler.generateRay(17, 42);
        const Ray continuous = sampler.generateRay(17.0, 43.0);

        // 3. Assert
        EXPECT_EQ(corner.getOrigin().x(), continuous.getOrigin().x());
        EXPECT_EQ(corner.getOrigin().y(), continuous.getOrigin().y());
        EXPECT_EQ(corner.getOrigin().z(), continuous.getOrigin().z());
        EXPECT_EQ(corner.getDirection().x(), continuous.getDirection().x());
        EXPECT_EQ(corner.getDirection().y(), continuous.getDirection().y());
        EXPECT_EQ(corner.getDirection().z(), continuous.getDirection().z());
    }
}

// A sampler of a camera and one of its snapshot give the same rays
TEST(CameraRaySamplerTest, CameraAndSnapshotGiveTheSameRays) {
    // 1. Arrange
    const int modes[] = {Camera::PROJECTION_MODE_ORTHOGONAL, Camera::PROJECTION_MODE_PERSPECTIVE};

    for ( int mode = 0; mode < 2; mode++ ) {
        Camera camera;
        placeCamera(camera, modes[mode]);
        CameraSnapshot *snapshot = camera.exportToCameraSnapshot();

        // 2. Act
        const Ray fromCamera = CameraRaySampler(camera).generateRay(123.25, 77.5);
        const Ray fromSnapshot = CameraRaySampler(*snapshot).generateRay(123.25, 77.5);

        // 3. Assert
        expectSameVector(fromCamera.getOrigin(), fromSnapshot.getOrigin(), 1.0e-12);
        expectSameVector(fromCamera.getDirection(), fromSnapshot.getDirection(), 1.0e-12);
        delete snapshot;
    }
}

// Center, edges and corners of the viewport, in perspective projection
TEST(CameraRaySamplerTest, PerspectiveRaysSpanTheFieldOfView) {
    // 1. Arrange
    Camera camera;
    placeCamera(camera, Camera::PROJECTION_MODE_PERSPECTIVE);
    const CameraRaySampler sampler(camera);
    const double tanHalfFov = std::tan(35.0 * PI / 180.0);

    // 2. Act
    const Vector3Dd center = sampler.generateRay(300.0, 100.0).getDirection().normalized();
    const Vector3Dd top = sampler.generateRay(300.0, 0.0).getDirection();
    const Vector3Dd right = sampler.generateRay(600.0, 100.0).getDirection();

    // 3. Assert
    expectSameVector(center, camera.getFront(), 1.0e-12);
    expectSameVector(sampler.getFront(), camera.getFront(), 0.0);
    expectSameVector(sampler.getLeft(), camera.getLeft(), 0.0);
    expectSameVector(sampler.getUp(), camera.getUp(), 0.0);
    expectSameVector(sampler.getEyePosition(), camera.getPosition(), 0.0);
    EXPECT_NEAR(top.dotProduct(camera.getUp()) / top.dotProduct(camera.getFront()), tanHalfFov, 1.0e-12);
    EXPECT_NEAR(-right.dotProduct(camera.getLeft()) / right.dotProduct(camera.getFront()), 3.0 * tanHalfFov, 1.0e-12);
    EXPECT_NEAR(sampler.getViewPlaneHeight(), 2.0 * tanHalfFov, 1.0e-12);
    EXPECT_NEAR(sampler.getViewPlaneWidth(), 6.0 * tanHalfFov, 1.0e-12);
}

TEST(CameraRaySamplerTest, OrthogonalViewPlaneSize) {
    // 1. Arrange
    Camera camera;
    placeCamera(camera, Camera::PROJECTION_MODE_ORTHOGONAL);
    const CameraRaySampler sampler(camera);

    // 2. Act
    const Vector3Dd left = sampler.generateRay(0.0, 100.0).getOrigin();
    const Vector3Dd right = sampler.generateRay(600.0, 100.0).getOrigin();
    const Vector3Dd top = sampler.generateRay(300.0, 0.0).getOrigin();
    const Vector3Dd bottom = sampler.generateRay(300.0, 200.0).getOrigin();

    // 3. Assert
    EXPECT_NEAR(right.subtract(left).length(), sampler.getViewPlaneWidth(), 1.0e-12);
    EXPECT_NEAR(top.subtract(bottom).length(), sampler.getViewPlaneHeight(), 1.0e-12);
}

// projectDirection inverts generateRay(double, double), whatever the length
// of the direction
TEST(CameraRaySamplerTest, ProjectDirectionInvertsGenerateRay) {
    // 1. Arrange
    Camera camera;
    placeCamera(camera, Camera::PROJECTION_MODE_PERSPECTIVE);
    const CameraRaySampler sampler(camera);
    const double positions[][2] = {{0.25, 0.25}, {599.5, 199.5}, {300.0, 100.0}, {17.25, 190.5}, {599.75, 0.5}};

    for ( int i = 0; i < 5; i++ ) {
        const Vector3Dd direction = sampler.generateRay(positions[i][0], positions[i][1]).getDirection().multiply(7.0);
        double x = -1.0;
        double y = -1.0;

        // 2. Act
        const bool projected = sampler.projectDirection(direction, &x, &y);

        // 3. Assert
        EXPECT_TRUE(projected);
        EXPECT_NEAR(x, positions[i][0], 1.0e-9);
        EXPECT_NEAR(y, positions[i][1], 1.0e-9);
    }
}

TEST(CameraRaySamplerTest, ProjectDirectionRejectsDirectionsOutsideTheView) {
    // 1. Arrange
    Camera camera;
    placeCamera(camera, Camera::PROJECTION_MODE_PERSPECTIVE);
    const CameraRaySampler sampler(camera);
    const Vector3Dd outside = sampler.generateRay(650.0, 100.0).getDirection();
    double x = -1.0;
    double y = -1.0;

    // 2. Act & 3. Assert
    EXPECT_FALSE(sampler.projectDirection(camera.getFront().multiply(-1.0), &x, &y));
    EXPECT_FALSE(sampler.projectDirection(outside, &x, &y));
    EXPECT_EQ(-1.0, x);
    EXPECT_EQ(-1.0, y);

    Camera orthogonal;
    placeCamera(orthogonal, Camera::PROJECTION_MODE_ORTHOGONAL);
    EXPECT_FALSE(CameraRaySampler(orthogonal).projectDirection(orthogonal.getFront(), &x, &y));
}

// generateDirection is the ray direction scaled to unit depth
TEST(CameraRaySamplerTest, GenerateDirectionHasUnitDepth) {
    // 1. Arrange
    Camera camera;
    placeCamera(camera, Camera::PROJECTION_MODE_PERSPECTIVE);
    const CameraRaySampler sampler(camera);

    // 2. Act
    const Vector3Dd direction = sampler.generateDirection(17.25, 190.5);
    const Vector3Dd rayDirection = sampler.generateRay(17.25, 190.5).getDirection();

    // 3. Assert
    EXPECT_NEAR(direction.dotProduct(sampler.getFront()), 1.0, 1.0e-12);
    expectSameVector(direction, rayDirection.multiply(1.0 / rayDirection.dotProduct(sampler.getFront())), 1.0e-12);
    const Vector3Dd center = sampler.generateDirection(300.0, 100.0);
    expectSameVector(center, sampler.getFront(), 1.0e-12);
}
