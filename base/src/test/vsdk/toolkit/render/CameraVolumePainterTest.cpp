#include <cmath>
#include <gtest/gtest.h>

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/render/CameraVolumePainter.h"
#include "vsdk/toolkit/render/gizmo/Gizmo3DDrawList.h"

/*
C++ counterpart of Java's `CameraVolumePainterTest`.
*/
namespace {

const double EPS = 1.0e-9;

Camera createCamera(int projectionMode)
{
    Camera camera;

    camera.setProjectionMode(projectionMode);
    camera.updateViewportResize(400, 200);
    camera.setNearPlaneDistance(1);
    camera.setFarPlaneDistance(10);
    return camera;
}

}

TEST(CameraVolumePainterTest, given_perspectiveCamera_when_painted_then_isTheOriginAndTheVolume)
{
    // 1. Arrange
    Camera camera = createCamera(Camera::PROJECTION_MODE_PERSPECTIVE);
    Gizmo3DDrawList list;

    // Action
    CameraVolumePainter::paint(&list, &camera);

    // Assert
    ASSERT_EQ(list.getPrimitives().size(), 2);
    const Gizmo3DDrawList::Primitive& origin = list.getPrimitives().get(0);
    const Gizmo3DDrawList::Primitive& volume = list.getPrimitives().get(1);
    EXPECT_EQ(origin.getNumberOfVertices(), 3 * 2);
    EXPECT_EQ(origin.getLineWidth(), CameraVolumePainter::ORIGIN_LINE_WIDTH);
    EXPECT_EQ(origin.getColor(0).distance(CameraVolumePainter::ORIGIN_COLOR), 0.0);
    EXPECT_NEAR(origin.getVertex(1).x(), CameraVolumePainter::ORIGIN_SIZE, EPS);
    // Two planes of 8 segments, and 4 edges
    EXPECT_EQ(volume.getNumberOfVertices(), (8 + 8 + 4) * 2);
    EXPECT_EQ(volume.getLineWidth(), CameraVolumePainter::FRUSTUM_LINE_WIDTH);
    EXPECT_EQ(volume.getColor(0).distance(CameraVolumePainter::FRUSTUM_COLOR), 0.0);
    // The near frame is as tall as the field of view at the near plane,
    // and as wide as the aspect of the viewport gives
    double yn = 2 * 1 * java::Math::tan(java::Math::toRadians(camera.getFov()) / 2);
    const Vector3Dd& corner = volume.getVertex(0);
    EXPECT_NEAR(corner.x(), 1, EPS);
    EXPECT_NEAR(corner.y(), -yn, EPS);
    EXPECT_NEAR(corner.z(), -yn / 2, EPS);
    // The far plane starts after the 8 segments of the near one
    EXPECT_NEAR(volume.getVertex(16).x(), 10, EPS);
    EXPECT_NEAR(volume.getVertex(16).z(), -yn * 5, EPS);
}

TEST(CameraVolumePainterTest, given_orthogonalCamera_when_painted_then_bothPlanesHaveTheSameFrame)
{
    // 1. Arrange
    Camera camera = createCamera(Camera::PROJECTION_MODE_ORTHOGONAL);
    Gizmo3DDrawList list;

    // Action
    CameraVolumePainter::paint(&list, &camera);

    // Assert
    const Gizmo3DDrawList::Primitive& volume = list.getPrimitives().get(1);
    for ( int i = 0; i < 16; i++ ) {
        EXPECT_NEAR(volume.getVertex(16 + i).y(), volume.getVertex(i).y(), EPS);
        EXPECT_NEAR(volume.getVertex(16 + i).z(), volume.getVertex(i).z(), EPS);
    }
    // Wider viewport: the frame is 1 wide and as tall as the aspect gives
    EXPECT_NEAR(volume.getVertex(0).y(), -0.5, EPS);
    EXPECT_NEAR(volume.getVertex(0).z(), -0.25, EPS);
}
