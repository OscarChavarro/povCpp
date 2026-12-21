#include <cmath>
#include <gtest/gtest.h>
#include "vsdk/toolkit/io/geometry/vrml/WrlCameraMapping.h"

namespace {

const double TOLERANCE = 1e-12;

/// VRML is Y up, VITRAL Z up: +90 degrees about X
Matrix4x4d
yUpToZUp()
{
    return Matrix4x4d().axisRotation(M_PI / 2.0, Vector3Dd(1, 0, 0));
}

void
expectNear(const Vector3Dd &a, const Vector3Dd &b, double tolerance = TOLERANCE)
{
    EXPECT_NEAR(a.x(), b.x(), tolerance);
    EXPECT_NEAR(a.y(), b.y(), tolerance);
    EXPECT_NEAR(a.z(), b.z(), tolerance);
}

}

TEST(WrlCameraMappingTest, DefaultViewpointIsTheDefaultVitralView)
{
    Camera camera;
    WrlCameraMapping::applyViewpoint(Vector3Dd(0, 0, 10), Vector3Dd(0, 0, 1), 0.0,
        WrlCameraMapping::getDefaultFieldOfView(), yUpToZUp(), &camera);
    expectNear(camera.getPosition(), Vector3Dd(0, -10, 0));
    expectNear(camera.getFront(), Vector3Dd(0, 1, 0));
    expectNear(camera.getUp(), Vector3Dd(0, 0, 1));
    expectNear(camera.getLeft(), Vector3Dd(-1, 0, 0));
    EXPECT_NEAR(camera.getFov(), 45.0, 1e-4);
}

TEST(WrlCameraMappingTest, CameraViewpointCameraRoundTrip)
{
    Matrix4x4d toVitral = yUpToZUp();
    Matrix4x4d toVrml = toVitral.inverse();
    int count = 0;
    for ( double ax = -1.0; ax <= 1.0; ax += 0.5 ) {
        for ( double ay = -1.0; ay <= 1.0; ay += 0.5 ) {
            for ( double angle = 0.0; angle <= M_PI + 1e-9; angle += M_PI / 6.0 ) {
                Vector3Dd axis(ax, ay, 0.7);
                Camera first;
                first.updateViewportResize(640, 480);
                WrlCameraMapping::applyViewpoint(Vector3Dd(ax, ay, 3), axis, angle, 0.6, toVitral, &first);

                Vector3Dd position;
                Vector3Dd outAxis;
                double outAngle = 0.0;
                double fieldOfView = 0.0;
                WrlCameraMapping::computeViewpoint(first, toVrml, &position, &outAxis, &outAngle, &fieldOfView);
                EXPECT_NEAR(outAxis.length(), 1.0, TOLERANCE);
                EXPECT_GE(outAngle, 0.0);
                EXPECT_LE(outAngle, M_PI + TOLERANCE);
                EXPECT_NEAR(fieldOfView, 0.6, TOLERANCE);
                expectNear(position, Vector3Dd(ax, ay, 3));

                Camera second;
                second.updateViewportResize(640, 480);
                WrlCameraMapping::applyViewpoint(position, outAxis, outAngle, fieldOfView, toVitral, &second);
                expectNear(second.getFront(), first.getFront(), 1e-9);
                expectNear(second.getUp(), first.getUp(), 1e-9);
                expectNear(second.getLeft(), first.getLeft(), 1e-9);
                count++;
            }
        }
    }
    EXPECT_EQ(count, 175);
}

/// An upside down view: half a turn about the view direction, where an axis from a cross product vanishes
TEST(WrlCameraMappingTest, UpsideDownCameraHasAHalfTurn)
{
    Camera camera;
    camera.setPosition(Vector3Dd(0, 0, 5));
    camera.setFocusedPositionDirect(Vector3Dd(0, 0, 4));
    camera.setUpDirect(Vector3Dd(0, -1, 0));
    camera.setLeftDirect(Vector3Dd(0, -1, 0).crossProduct(Vector3Dd(0, 0, -1)));
    camera.updateVectors();
    Vector3Dd position;
    Vector3Dd axis;
    double angle = 0.0;
    double fieldOfView = 0.0;
    WrlCameraMapping::computeViewpoint(camera, Matrix4x4d(), &position, &axis, &angle, &fieldOfView);
    EXPECT_NEAR(angle, M_PI, TOLERANCE);
    EXPECT_NEAR(std::fabs(axis.z()), 1.0, TOLERANCE);

    Camera back;
    WrlCameraMapping::applyViewpoint(position, axis, angle, fieldOfView, Matrix4x4d(), &back);
    expectNear(back.getUp(), Vector3Dd(0, -1, 0));
    expectNear(back.getFront(), Vector3Dd(0, 0, -1));
}

/// fieldOfView is the angle of the smaller side: the width for a portrait viewport
TEST(WrlCameraMappingTest, FieldOfViewTakesTheSmallerSide)
{
    EXPECT_NEAR(WrlCameraMapping::verticalDegrees(M_PI / 2.0, 2.0), 90.0, TOLERANCE);
    double portrait = WrlCameraMapping::verticalDegrees(M_PI / 2.0, 0.5);
    EXPECT_NEAR(std::tan(portrait * M_PI / 360.0) * 0.5, 1.0, TOLERANCE);
    EXPECT_NEAR(WrlCameraMapping::fieldOfViewOf(portrait, 0.5), M_PI / 2.0, TOLERANCE);

    Camera camera;
    camera.updateViewportResize(300, 600);
    WrlCameraMapping::applyViewpoint(Vector3Dd(0, 0, 0), Vector3Dd(0, 0, 1), 0.0, 1.0, Matrix4x4d(), &camera);
    EXPECT_NEAR(camera.getFov(), WrlCameraMapping::verticalDegrees(1.0, 0.5), TOLERANCE);
    EXPECT_GT(camera.getFov(), 1.0 * 180.0 / M_PI);
}

/// A scaled and sheared parent keeps the view direction of the transformed axes, orthonormal
TEST(WrlCameraMappingTest, ScaledPlacementGivesAnOrthonormalCamera)
{
    Matrix4x4d placement = Matrix4x4d().scale(2, 1, 0.5).multiply(Matrix4x4d().axisRotation(0.3, Vector3Dd(1, 1, 0)));
    Camera camera;
    WrlCameraMapping::applyViewpoint(Vector3Dd(1, 2, 3), Vector3Dd(0, 1, 0), 0.4, 0.8, placement, &camera);
    EXPECT_NEAR(camera.getFront().dotProduct(camera.getUp()), 0.0, TOLERANCE);
    EXPECT_NEAR(camera.getFront().dotProduct(camera.getLeft()), 0.0, TOLERANCE);
    EXPECT_NEAR(camera.getUp().length(), 1.0, TOLERANCE);
    expectNear(camera.getPosition(), placement.multiply(Vector3Dd(1, 2, 3)));
    Vector3Dd expectedFront = placement.multiply(
        Matrix4x4d().axisRotation(0.4, Vector3Dd(0, 1, 0)).multiply(Vector3Dd(0, 0, -1))).normalized();
    expectNear(camera.getFront(), expectedFront);
}
