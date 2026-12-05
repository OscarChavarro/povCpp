#include <gtest/gtest.h>

#include <cmath>

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/geometry/element/Intersection.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/volume/Arrow.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/SimpleScene.h"
#include "vsdk/toolkit/gui/gizmo/RayGizmo.h"

/*
C++ counterpart of Java's `RayGizmoViewThicknessTest`. The scenes built by
the gizmo are owned by the caller, and the geometries of its ray arrows by
the gizmo (until its next scene).
*/
namespace {
const double EPS = 1.0e-9;

class ArrowDimensions {
public:
    double baseLength;
    double headLength;
    double baseRadius;
    double headRadius;
};

ArrowDimensions buildIntersectingRayArrow(double hitDistance)
{
    RayGizmo gizmo([hitDistance](const Ray&) -> Intersection* {
        return new Intersection(hitDistance, Vector3Dd(0, 0, hitDistance),
                                Vector3Dd(0, 1, 0));
    }, 0);
    gizmo.setRay(Ray(Vector3Dd(0, 0, 0), Vector3Dd(0, 0, 1)), 0.0);
    gizmo.acquireSnapshot();
    Camera camera;
    SimpleScene* scene = gizmo.buildScene(&camera);
    Arrow* arrow = dynamic_cast<Arrow*>(
        scene->getSimpleBodies().get(0)->getGeometry());
    ArrowDimensions d;
    d.baseLength = arrow->getBaseLength();
    d.headLength = arrow->getHeadLength();
    d.baseRadius = arrow->getBaseRadius();
    d.headRadius = arrow->getHeadRadius();
    delete scene;
    return d;
}
}

TEST(RayGizmoViewThicknessTest, perspectiveThickness_isNormalizedAgainstTheVerticalFov)
{
    // 1. Arrange
    Camera camera;
    camera.setProjectionMode(Camera::PROJECTION_MODE_PERSPECTIVE);
    camera.setFov(60.0);

    // Action
    double firstViewThicknessScale = RayGizmo::calculateViewThicknessScale(&camera);

    camera.setFov(30.0);
    double secondViewThicknessScale = RayGizmo::calculateViewThicknessScale(&camera);

    // Assert
    EXPECT_NEAR(firstViewThicknessScale, 1.0, EPS);
    EXPECT_NEAR(secondViewThicknessScale,
        std::tan(java::Math::toRadians(15.0)) /
        std::tan(java::Math::toRadians(30.0)), EPS);
}

TEST(RayGizmoViewThicknessTest, orthographicThickness_isInverseToTheZoom)
{
    // 1. Arrange
    Camera camera;
    camera.setProjectionMode(Camera::PROJECTION_MODE_ORTHOGONAL);
    camera.setOrthogonalZoom(4.0);

    // Action
    double viewThicknessScale = RayGizmo::calculateViewThicknessScale(&camera);

    // Assert
    EXPECT_NEAR(viewThicknessScale, 0.25, EPS);
}

TEST(RayGizmoViewThicknessTest, normalLength_occupiesTwentyPercentOfTheVisibleHeightAtTheHitDepth)
{
    // 1. Arrange
    Camera camera;
    camera.setProjectionMode(Camera::PROJECTION_MODE_PERSPECTIVE);
    camera.setFov(60.0);
    camera.updateViewportResize(800, 400);
    camera.setPosition(Vector3Dd(0, 0, 0));
    camera.setFocusedPositionMaintainingOrthogonality(Vector3Dd(0, 0, 1));
    double visibleHeight = 2.0 * 10.0 * std::tan(java::Math::toRadians(30.0));

    // Action
    double length = RayGizmo::calculateVisibleNormalLength(&camera,
        Vector3Dd(0, 0, 10));

    // Assert
    EXPECT_NEAR(length, 0.20 * visibleHeight, EPS);
}

TEST(RayGizmoViewThicknessTest, missingRayLength_isTwiceTheVisibleNormalLength)
{
    // 1. Arrange
    Camera camera;
    camera.setProjectionMode(Camera::PROJECTION_MODE_PERSPECTIVE);
    camera.setFov(60.0);
    camera.setPosition(Vector3Dd(0, 0, 0));
    camera.setFocusedPositionMaintainingOrthogonality(Vector3Dd(0, 0, 1));
    Vector3Dd origin(0, 0, 10);

    // Action
    double missingRayLength = RayGizmo::calculateMissingRayLength(&camera, origin);
    double visibleNormalLength = RayGizmo::calculateVisibleNormalLength(&camera, origin);

    // Assert
    EXPECT_NEAR(missingRayLength, 2.0 * visibleNormalLength, EPS);
}

TEST(RayGizmoViewThicknessTest, missingSceneRay_usesViewNormalizedWidthAndLength)
{
    // 1. Arrange
    RayGizmo gizmo(nullptr, 0);
    gizmo.setRay(Ray(Vector3Dd(0, 0, 0), Vector3Dd(0, 0, 1)), 0.0);
    gizmo.acquireSnapshot();

    Camera camera;
    camera.setProjectionMode(Camera::PROJECTION_MODE_PERSPECTIVE);
    camera.setFov(30.0);

    SimpleScene* scene = gizmo.buildScene(&camera);
    SimpleBody* ray = scene->getSimpleBodies().get(0);
    double expected = RayGizmo::calculateViewThicknessScale(&camera);

    // Action
    double missingLength = RayGizmo::calculateMissingRayLength(&camera,
        Vector3Dd(0, 0, 0));

    // Assert
    Arrow* rayArrow = dynamic_cast<Arrow*>(ray->getGeometry());
    ASSERT_NE(rayArrow, nullptr);
    EXPECT_NEAR(ray->getScale().x(), expected, EPS);
    EXPECT_NEAR(ray->getScale().y(), expected, EPS);
    EXPECT_NEAR(ray->getScale().z(), 1.0, EPS);
    EXPECT_NEAR(rayArrow->getBaseLength(), missingLength - 1.0, EPS);
    EXPECT_NEAR(rayArrow->getHeadLength(), 1.0, EPS);
    delete scene;
}

TEST(RayGizmoViewThicknessTest, intersectingRays_keepTheSameTipLengthWhileTheirShaftsReachTheHit)
{
    // Action
    ArrowDimensions shortRay = buildIntersectingRayArrow(3.0);
    ArrowDimensions longRay = buildIntersectingRayArrow(9.0);

    // Assert
    EXPECT_NEAR(shortRay.headLength, 1.0, EPS);
    EXPECT_NEAR(longRay.headLength, 1.0, EPS);
    EXPECT_NEAR(shortRay.baseLength, 2.0, EPS);
    EXPECT_NEAR(longRay.baseLength, 8.0, EPS);
    EXPECT_NEAR(shortRay.headRadius / shortRay.baseRadius,
                longRay.headRadius / longRay.baseRadius, EPS);
}
