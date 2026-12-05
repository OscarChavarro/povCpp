#include <cmath>
#include <gtest/gtest.h>

#include "java/lang/Math.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/geometry/volume/Box.h"
#include "vsdk/toolkit/environment/geometry/volume/Tube.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/gui/MouseEvent.h"
#include "vsdk/toolkit/gui/gizmo/CameraControlGizmo.h"
#include "vsdk/toolkit/gui/gizmo/CameraControlGizmoAnimation.h"
#include "vsdk/toolkit/gui/gizmo/CameraControlGizmoInteractionTechnique.h"

/*
Exercises the model of the `CameraControlGizmo` (26 regions and a compass),
the views it computes, the camera animation and the mouse interaction. C++
counterpart of Java's `CameraControlGizmoTest`.
*/
namespace {

const double EPS = 1e-6;

Matrix4x4d cameraRotation(const Vector3Dd& front, const Vector3Dd& upHint)
{
    Matrix4x4d r;
    CameraControlGizmo::createCameraRotation(front, upHint, &r);
    return r;
}

/** Perspective camera at (0, -5, 0) looking at the origin (+Y), Z up. */
void frontCamera(Camera& camera)
{
    camera.setPosition(Vector3Dd(0, -5, 0));
    camera.setRotation(cameraRotation(Vector3Dd(0, 1, 0), Vector3Dd(0, 0, 1)));
    camera.setFocusedPositionDirect(Vector3Dd(0, 0, 0));
    camera.updateVectors();
}

Vector3Dd front(const Matrix4x4d& r)
{
    return Vector3Dd(r.get(0, 0), r.get(1, 0), r.get(2, 0));
}

Vector3Dd up(const Matrix4x4d& r)
{
    return Vector3Dd(r.get(0, 2), r.get(1, 2), r.get(2, 2));
}

MouseEvent mouse(int x, int y)
{
    MouseEvent e;
    e.setX(x);
    e.setY(y);
    e.setButton(MouseEvent::BUTTON1);
    e.setModifiers(MouseEvent::BUTTON1_DOWN_MASK);
    return e;
}

}

TEST(CameraControlGizmoTest, given_gizmo_when_built_then_has26BoxesAndOneTubeWithExpectedKinds)
{
    // 1. Arrange
    CameraControlGizmo gizmo;
    int faces = 0;
    int edges = 0;
    int corners = 0;

    // Action
    const int region1 = gizmo.findRegion(0, 0, 1);
    const int region2 = gizmo.findRegion(0, -1, 0);
    const java::String regionName = gizmo.regionName(gizmo.findRegion(1, -1, 1));

    // Assert
    EXPECT_EQ(gizmo.getParts().size(), CameraControlGizmo::NUMBER_OF_PARTS);
    for ( int r = 0; r < CameraControlGizmo::NUMBER_OF_CUBE_REGIONS; r++ ) {
        EXPECT_NE(dynamic_cast<Box*>(gizmo.getParts().get(r)->getGeometry()),
            nullptr);
        switch ( gizmo.getRegionKind(r) ) {
          case CameraControlGizmo::KIND_FACE:
            faces++;
            break;
          case CameraControlGizmo::KIND_EDGE:
            edges++;
            break;
          case CameraControlGizmo::KIND_CORNER:
            corners++;
            break;
          default:
            break;
        }
    }
    EXPECT_NE(dynamic_cast<Tube*>(gizmo.getParts().get(
        CameraControlGizmo::COMPASS_REGION)->getGeometry()), nullptr);
    EXPECT_EQ(faces, 6);
    EXPECT_EQ(edges, 12);
    EXPECT_EQ(corners, 8);
    EXPECT_STREQ(gizmo.getFaceLabel(region1).c_str(), "TOP");
    EXPECT_STREQ(gizmo.getFaceLabel(region2).c_str(),
        "FRONT");
    EXPECT_STREQ(regionName.c_str(),
        "TOP FRONT RIGHT");
}

TEST(CameraControlGizmoTest, given_frontCamera_when_centerOfGizmoPicked_then_frontFaceIsFound)
{
    // 1. Arrange
    CameraControlGizmo gizmo;
    Camera camera;
    frontCamera(camera);
    gizmo.setCamera(&camera);
    gizmo.placeInViewport(400, 80, 20, nullptr);
    int cx = gizmo.getHudX() + gizmo.getSizeInPixels() / 2;
    int cy = gizmo.getHudY() + gizmo.getSizeInPixels() / 2;
    // Upper part of the square: the top edge of the front face
    int top = gizmo.getHudY() + (int)(gizmo.getSizeInPixels() *
        (0.5 - 0.9 / (2 * CameraControlGizmo::HUD_HALF_EXTENT)));

    // Action
    const int pickedRegion1 = gizmo.pickRegion(cx, cy);
    const int region1 = gizmo.findRegion(0, -1, 0);
    const int pickedRegion2 = gizmo.pickRegion(cx, top);
    const int region2 = gizmo.findRegion(0, -1, 1);
    const int pickedRegion3 = gizmo.pickRegion(gizmo.getHudX() - 1, cy);

    // Assert
    EXPECT_EQ(pickedRegion1, region1);
    EXPECT_EQ(pickedRegion2, region2);
    EXPECT_EQ(pickedRegion3, CameraControlGizmo::NO_REGION);
}

TEST(CameraControlGizmoTest, given_frontView_when_topViewComputed_then_lookingDownWithFrontAtBottom)
{
    // 1. Arrange
    CameraControlGizmo gizmo;
    Camera camera;
    frontCamera(camera);
    Matrix4x4d r;

    // Action
    const bool rotationCalculated = gizmo.calculateViewRotation(gizmo.findRegion(0, 0, 1),
        camera.getRotation(), &r);

    // Assert
    ASSERT_TRUE(rotationCalculated);

    // Action
    const Vector3Dd frontDirection = front(r);
    // What was ahead (+Y) is up on the screen
    const Vector3Dd upDirection = up(r);

    // Assert
    EXPECT_NEAR(frontDirection.z(), -1, EPS);
    EXPECT_NEAR(upDirection.y(), 1, EPS);
}

TEST(CameraControlGizmoTest, given_cornerRegion_when_viewComputed_then_lookingFromCornerUpright)
{
    // 1. Arrange
    CameraControlGizmo gizmo;
    Camera camera;
    frontCamera(camera);
    Matrix4x4d r;
    double k = 1 / std::sqrt(3.0);

    // Action
    const bool rotationCalculated = gizmo.calculateViewRotation(gizmo.findRegion(1, -1, 1),
        camera.getRotation(), &r);

    // Assert
    ASSERT_TRUE(rotationCalculated);

    // Action
    const Vector3Dd frontDirection1 = front(r);
    const Vector3Dd frontDirection2 = front(r);
    const Vector3Dd frontDirection3 = front(r);
    const Vector3Dd upDirection1 = up(r);
    const Vector3Dd frontDirection4 = front(r);
    const Vector3Dd upDirection2 = up(r);

    // Assert
    EXPECT_NEAR(frontDirection1.x(), -k, EPS);
    EXPECT_NEAR(frontDirection2.y(), k, EPS);
    EXPECT_NEAR(frontDirection3.z(), -k, EPS);
    EXPECT_GT(upDirection1.z(), 0);
    EXPECT_LT(std::fabs(frontDirection4.dotProduct(upDirection2)), EPS);
}

TEST(CameraControlGizmoTest, given_animation_when_advanced_then_orbitsPivotAndReachesTarget)
{
    // 1. Arrange
    CameraControlGizmo gizmo;
    Camera camera;
    frontCamera(camera);
    Matrix4x4d target;

    // Action
    const bool rotationCalculated = gizmo.calculateViewRotation(gizmo.findRegion(1, 0, 0),
        camera.getRotation(), &target);
    CameraControlGizmoAnimation animation(&camera, target, 1.0);

    // Assert
    ASSERT_TRUE(rotationCalculated);
    EXPECT_NEAR(animation.getAngle(), java::Math::PI / 2, EPS);

    // Action
    animation.advance(0);
    animation.advance(500000000LL);

    // Assert
    // Half way: still 5 units from the pivot, turned 45 degrees
    EXPECT_NEAR(camera.getPosition().length(), 5, EPS);
    EXPECT_NEAR(camera.getFront().x(), -std::sqrt(0.5), EPS);
    EXPECT_TRUE(animation.isRunning());

    // Action
    animation.advance(999999999LL);
    const Vector3Dd frontDirection = front(camera.getRotation());
    animation.advance(1000000000LL);

    // Assert
    EXPECT_NEAR(frontDirection.x(), -1, 1e-6);
    EXPECT_FALSE(animation.isRunning());
    EXPECT_NEAR(camera.getPosition().x(), 5, EPS);
    EXPECT_NEAR(camera.getFocusedPosition().length(), 0, EPS);
}

TEST(CameraControlGizmoTest, given_halfTurn_when_axisAngleExtracted_then_angleIsPi)
{
    // 1. Arrange
    Matrix4x4d r = Matrix4x4d().axisRotation(java::Math::PI,
        Vector3Dd(0, 0, 1));
    double aa[4];

    // Action
    CameraControlGizmoAnimation::extractAxisAngle(r, aa);

    // Assert
    EXPECT_NEAR(aa[3], java::Math::PI, EPS);
    EXPECT_NEAR(std::fabs(aa[2]), 1, EPS);
}

TEST(CameraControlGizmoTest, given_technique_when_clickOnFace_then_animationTurnsCameraToThatView)
{
    // 1. Arrange
    CameraControlGizmo gizmo;
    Camera camera;
    frontCamera(camera);
    gizmo.setCamera(&camera);
    gizmo.placeInViewport(400, 0, 0, nullptr);
    CameraControlGizmoInteractionTechnique technique(&gizmo);
    int cx = gizmo.getHudX() + gizmo.getSizeInPixels() / 2;
    int top = gizmo.getHudY() + (int)(gizmo.getSizeInPixels() *
        (0.5 - 0.9 / (2 * CameraControlGizmo::HUD_HALF_EXTENT)));

    // Action
    const bool moveConsumed = technique.processMouseMovedEvent(mouse(cx, top));

    // Assert
    EXPECT_TRUE(moveConsumed);
    EXPECT_TRUE(gizmo.isActive());

    // Action
    const bool pressConsumed = technique.processMousePressedEvent(mouse(cx, top));
    const bool releaseConsumed = technique.processMouseReleasedEvent(mouse(cx, top));

    // Assert
    EXPECT_TRUE(pressConsumed);
    EXPECT_TRUE(releaseConsumed);
    EXPECT_TRUE(technique.isAnimating());

    // Action
    technique.advanceAnimation(0);
    technique.advanceAnimation(10000000000LL);

    // Assert
    EXPECT_FALSE(technique.isAnimating());
    // The top front edge: looking from (0, -1, 1)
    EXPECT_NEAR(camera.getFront().y(), std::sqrt(0.5), EPS);
    EXPECT_NEAR(camera.getFront().z(), -std::sqrt(0.5), EPS);
}

TEST(CameraControlGizmoTest, given_technique_when_draggingCube_then_cameraOrbitsKeepingUpright)
{
    // 1. Arrange
    CameraControlGizmo gizmo;
    Camera camera;
    frontCamera(camera);
    gizmo.setCamera(&camera);
    gizmo.placeInViewport(400, 0, 0, nullptr);
    CameraControlGizmoInteractionTechnique technique(&gizmo);
    int cx = gizmo.getHudX() + gizmo.getSizeInPixels() / 2;
    int cy = gizmo.getHudY() + gizmo.getSizeInPixels() / 2;

    // Action
    technique.processMousePressedEvent(mouse(cx, cy));
    const bool dragConsumed1 = technique.processMouseDraggedEvent(mouse(cx + 1, cy));
    const bool dragConsumed2 = technique.processMouseDraggedEvent(mouse(cx + 50, cy + 30));
    technique.processMouseReleasedEvent(mouse(cx + 50, cy + 30));

    // Assert
    EXPECT_FALSE(dragConsumed1);
    EXPECT_TRUE(dragConsumed2);
    EXPECT_FALSE(technique.isAnimating());
    EXPECT_NEAR(camera.getFocusedPosition().length(), 0, EPS);
    EXPECT_NEAR(camera.getPosition().length(), 5, EPS);
    // Moved down: the camera went up; moved right: it turned around Z
    EXPECT_GT(camera.getPosition().z(), 0);
    EXPECT_LT(camera.getPosition().x(), 0);
    EXPECT_NEAR(camera.getLeft().z(), 0, EPS);
}

TEST(CameraControlGizmoTest, given_compassDrag_when_cursorMoves_then_grabbedPointStaysUnderCursor)
{
    // 1. Arrange
    CameraControlGizmo gizmo;
    Camera camera;
    frontCamera(camera);
    // Looking from above and in front, so the compass is seen well
    camera.setRotation(cameraRotation(Vector3Dd(0, 1, -1), Vector3Dd(0, 0, 1)));
    camera.setPosition(Vector3Dd(0, -5, 5));
    camera.setFocusedPositionDirect(Vector3Dd(0, 0, 0));
    camera.updateVectors();
    gizmo.setCamera(&camera);
    gizmo.placeInViewport(400, 0, 0, nullptr);
    CameraControlGizmoInteractionTechnique technique(&gizmo);

    // Find a pixel over the compass, in front of the cube
    int x = -1;
    int y = -1;
    int s = gizmo.getSizeInPixels();
    for ( int py = s - 1; py >= 0 && x < 0; py-- ) {
        int px = gizmo.getHudX() + s / 2;
        if ( gizmo.pickRegion(px, gizmo.getHudY() + py) ==
             CameraControlGizmo::COMPASS_REGION ) {
            x = px;
            y = gizmo.getHudY() + py;
        }
    }
    ASSERT_GE(x, 0);
    double before = CameraControlGizmo::compassAngleAt(x - gizmo.getHudX(),
        y - gizmo.getHudY(), *gizmo.getHudCamera());

    // Action
    technique.processMousePressedEvent(mouse(x, y));
    technique.processMouseDraggedEvent(mouse(x + 20, y));
    technique.processMouseReleasedEvent(mouse(x + 20, y));
    // With the new camera, the cursor is over the same point of the compass
    double after = CameraControlGizmo::compassAngleAt(x + 20 - gizmo.getHudX(),
        y - gizmo.getHudY(), *gizmo.getHudCamera());

    // Assert
    EXPECT_NEAR(after, before, 1e-3);
    EXPECT_NEAR(camera.getFront().z(), -std::sqrt(0.5), EPS);
}
