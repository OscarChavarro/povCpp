#include <set>
#include <string>
#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/geometry/volume/Box.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"
#include "vsdk/toolkit/render/PolyhedralBoundedSolidDebugHUDPainter.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"

/*
C++ counterpart of Java's `PolyhedralBoundedSolidDebugHUDPainterTest`: a
unit cube seen from the front, along the x axis, so its front face
(x = 0.5) hides the back one.
*/
namespace {

const int SIZE = 400;
const int FONT_SIZE = 12;

void initCamera(Camera& camera)
{
    camera.setProjectionMode(Camera::PROJECTION_MODE_PERSPECTIVE);
    camera.updateViewportResize(SIZE, SIZE);
    camera.setPosition(Vector3Dd(5, 0, 0));
    camera.setFocusedPositionMaintainingOrthogonality(Vector3Dd(0, 0, 0));
    camera.updateVectors();
}

PolyhedralBoundedSolid* createCube()
{
    Box box(Vector3Dd(1, 1, 1));

    return box.exportToPolyhedralBoundedSolid();
}

/**
@return the index of the face whose vertices are all at the front (x = 0.5)
*/
int findFrontFace(PolyhedralBoundedSolid* solid)
{
    for ( int i = 0; i < (int)solid->getPolygonsList().size(); i++ ) {
        _PolyhedralBoundedSolidFace* face = solid->getPolygonsList().get(i);
        _PolyhedralBoundedSolidHalfEdge* start =
            face->boundariesList.get(0)->boundaryStartHalfEdge;
        _PolyhedralBoundedSolidHalfEdge* he = start;
        bool front = true;

        do {
            front = front && he->startingVertex->position.x() > 0.25;
            he = he->next();
        } while ( he != start );
        if ( front ) {
            return i;
        }
    }
    return -1;
}

}

TEST(PolyhedralBoundedSolidDebugHUDPainterTest, given_cubeSeenFromTheFront_when_vertexLabelsPainted_then_onlyTheFrontVerticesAreListed)
{
    // 1. Arrange
    PolyhedralBoundedSolid* solid = createCube();
    Camera camera;
    Gizmo2DDrawList list;
    std::set<std::string> frontIds;
    std::set<std::string> labelledIds;

    initCamera(camera);
    for ( int i = 0; i < (int)solid->getVerticesList().size(); i++ ) {
        _PolyhedralBoundedSolidVertex* v = solid->getVerticesList().get(i);
        if ( v->position.x() > 0.25 ) {
            frontIds.insert(std::to_string(v->id));
        }
    }

    // Action
    PolyhedralBoundedSolidDebugHUDPainter::paintDebugVertexLabels(&list,
        solid, &camera, SIZE, SIZE, FONT_SIZE);

    // Assert
    // Each back vertex projects near a front one, and shares its label
    java::ArrayList<Gizmo2DDrawList::Primitive> labels =
        list.getPrimitivesInDrawingOrder();
    ASSERT_EQ(labels.size(), 4);
    for ( int i = 0; i < (int)labels.size(); i++ ) {
        const Gizmo2DDrawList::Primitive& label = labels.get(i);
        EXPECT_EQ(label.getKind(), Gizmo2DDrawList::Kind::LABEL);
        EXPECT_EQ(label.getColor().distance(
            PolyhedralBoundedSolidDebugHUDPainter::VERTEX_LABEL_COLOR), 0.0);
        EXPECT_EQ(label.getFontSize(), FONT_SIZE);
        labelledIds.insert(std::string(label.getText().c_str()));
    }
    EXPECT_EQ(labelledIds, frontIds);
    delete solid;
}

TEST(PolyhedralBoundedSolidDebugHUDPainterTest, given_frontFace_when_faceLabelPainted_then_isItsIdAtTheCenterOfTheViewport)
{
    // 1. Arrange
    PolyhedralBoundedSolid* solid = createCube();
    Camera camera;
    Gizmo2DDrawList list;
    Gizmo2DDrawList none;
    int faceIndex = findFrontFace(solid);

    initCamera(camera);

    // Action
    PolyhedralBoundedSolidDebugHUDPainter::paintSelectedFaceLabel(&list,
        solid, faceIndex, &camera, SIZE, SIZE, FONT_SIZE);
    PolyhedralBoundedSolidDebugHUDPainter::paintSelectedFaceLabel(&none,
        solid, (int)solid->getPolygonsList().size(), &camera, SIZE, SIZE,
        FONT_SIZE);

    // Assert
    ASSERT_GE(faceIndex, 0);
    java::ArrayList<Gizmo2DDrawList::Primitive> labels =
        list.getPrimitivesInDrawingOrder();
    ASSERT_EQ(labels.size(), 1);
    const Gizmo2DDrawList::Primitive& label = labels.get(0);
    EXPECT_EQ(std::string(label.getText().c_str()),
              std::to_string(solid->getPolygonsList().get(faceIndex)->id));
    EXPECT_EQ(label.getColor().distance(
        PolyhedralBoundedSolidDebugHUDPainter::FACE_LABEL_COLOR), 0.0);
    EXPECT_EQ(label.getX(0), SIZE / 2.0);
    EXPECT_EQ(label.getY(0), SIZE / 2.0);
    EXPECT_TRUE(none.isEmpty());
    delete solid;
}
