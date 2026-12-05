#include <cmath>
#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/media/Calligraphic2DBuffer.h"
#include "vsdk/toolkit/render/hiddenLine/WireframeRenderer.h"
#include "vsdk/toolkit/environment/camera/CameraRaySampler.h"

// A triangle whose vertices are in the projectors of three pixels
static TriangleMesh *createMesh(const Camera &camera, const int pixels[3][2]) {
    TriangleMesh *mesh = new TriangleMesh();

    mesh->initVertexPositionsArray(3);
    mesh->initTriangleArrays(1);
    for ( int i = 0; i < 3; i++ ) {
        const Ray ray = CameraRaySampler(camera).generateRay(pixels[i][0], pixels[i][1]);
        const Vector3Dd p = ray.getOrigin().add(ray.getDirection().multiply(4 + 5*i));

        mesh->getVertexPositions().set(3*i, p.x());
        mesh->getVertexPositions().set(3*i + 1, p.y());
        mesh->getVertexPositions().set(3*i + 2, p.z());
        mesh->getTriangleIndexes().set(i, i);
    }
    return mesh;
}

// Coordinate in the range [-1, 1] of a pixel, as seen by its projector
static void expectPixel(Vector3Dd *actual, const int pixel[2]) {
    EXPECT_NEAR(pixel[0]/150.0 - 1, actual->x(), 1.0e-6);
    EXPECT_NEAR(1 - (pixel[1] + 1)/100.0, actual->y(), 1.0e-6);
    delete actual;
}

// The objects used to be projected smaller than they are seen
TEST(WireframeRendererTest, DrawsTheVerticesInTheirPixels) {
    // 1. Arrange
    const int pixels[3][2] = {{40, 60}, {250, 90}, {100, 180}};
    Camera camera;
    camera.setPosition(Vector3Dd(1, -5, 3));
    camera.setFocusedPositionMaintainingOrthogonality(Vector3Dd(2, 1, 0));
    camera.updateViewportResize(300, 200);
    TriangleMesh *mesh = createMesh(camera, pixels);
    SimpleBody body;
    body.setGeometry(mesh);
    java::ArrayList<SimpleBody*> bodies;
    bodies.add(&body);
    Calligraphic2DBuffer lines;

    // Action
    WireframeRenderer::execute(&lines, bodies, &camera);

    // Assert
    ASSERT_EQ(3, lines.getNumLines());
    for ( int i = 0; i < 3; i++ ) {
        expectPixel(lines.get2DLinePoint0(i), pixels[i]);
        expectPixel(lines.get2DLinePoint1(i), pixels[(i + 1) % 3]);
    }
}

// Only the visible part is drawn: its ends are in the borders of the viewport
TEST(WireframeRendererTest, ClipsTheLinesToTheViewport) {
    // 1. Arrange
    const int pixels[3][2] = {{-60, 60}, {400, 60}, {150, -700}};
    Camera camera;
    camera.setPosition(Vector3Dd(1, -5, 3));
    camera.setFocusedPositionMaintainingOrthogonality(Vector3Dd(2, 1, 0));
    camera.updateViewportResize(300, 200);
    TriangleMesh *mesh = createMesh(camera, pixels);
    SimpleBody body;
    body.setGeometry(mesh);
    java::ArrayList<SimpleBody*> bodies;
    bodies.add(&body);
    Calligraphic2DBuffer lines;

    // Action
    WireframeRenderer::execute(&lines, bodies, &camera);

    // Assert
    ASSERT_GE(lines.getNumLines(), 1);
    Vector3Dd *start = lines.get2DLinePoint0(0);
    Vector3Dd *end = lines.get2DLinePoint1(0);
    EXPECT_NEAR(-1.0, start->x(), 1.0e-4);
    EXPECT_NEAR(1.0, end->x(), 1.0e-4);
    EXPECT_NEAR(0.39, start->y(), 1.0e-4);
    EXPECT_NEAR(0.39, end->y(), 1.0e-4);
    delete start;
    delete end;
}
