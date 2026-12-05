#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/geometry/volume/Box.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidEdge.h"
#include "vsdk/toolkit/environment/material/RendererConfiguration.h"
#include "vsdk/toolkit/render/PolyhedralBoundedSolidDebugPainter.h"
#include "vsdk/toolkit/render/gizmo/Gizmo3DDrawList.h"

/*
C++ counterpart of Java's `PolyhedralBoundedSolidDebugPainterTest`:
exercises the debug presentations of a solid, on a unit cube (12 edges,
8 vertices, 6 faces of 4 half edges).
*/
namespace {

const double EPS = 1.0e-9;

PolyhedralBoundedSolid* createCube()
{
    Box box(Vector3Dd(1, 1, 1));

    return box.exportToPolyhedralBoundedSolid();
}

void initCamera(Camera& camera)
{
    camera.setProjectionMode(Camera::PROJECTION_MODE_PERSPECTIVE);
    camera.updateViewportResize(400, 400);
    camera.setPosition(Vector3Dd(5, 3, 2));
    camera.setFocusedPositionMaintainingOrthogonality(Vector3Dd(0, 0, 0));
    camera.updateVectors();
}

bool sameColor(const ColorRgb& a, const ColorRgb& b)
{
    return a.distance(b) == 0.0;
}

int findVisibleEdge(PolyhedralBoundedSolid* solid, const Camera* camera)
{
    for ( long i = 0; i < solid->getEdgesList().size(); i++ ) {
        Gizmo3DDrawList seen;
        PolyhedralBoundedSolidDebugPainter::paintEdgeVisibility(&seen, solid,
            camera, (int)i);
        if ( !sameColor(seen.getPrimitives().get(0).getColor(0),
                 PolyhedralBoundedSolidDebugPainter::HIDDEN_EDGE_COLOR) ) {
            return (int)i;
        }
    }
    return -1;
}

}

TEST(PolyhedralBoundedSolidDebugPainterTest, given_cube_when_edgesPainted_then_twelveThinWhiteSegments)
{
    // 1. Arrange
    PolyhedralBoundedSolid* solid = createCube();
    Gizmo3DDrawList list;

    // Action
    PolyhedralBoundedSolidDebugPainter::paintEdges(&list, solid);

    // Assert
    ASSERT_EQ(list.getPrimitives().size(), 1);
    const Gizmo3DDrawList::Primitive& edges = list.getPrimitives().get(0);
    EXPECT_EQ(edges.getKind(), Gizmo3DDrawList::Kind::LINES);
    EXPECT_EQ(edges.getNumberOfVertices(), 12 * 2);
    EXPECT_EQ(edges.getLineWidth(),
        PolyhedralBoundedSolidDebugPainter::EDGE_LINE_WIDTH);
    EXPECT_EQ(edges.getDepthBias(),
        PolyhedralBoundedSolidDebugPainter::WIREFRAME_DEPTH_BIAS);
    EXPECT_TRUE(sameColor(edges.getColor(0), ColorRgb(1, 1, 1)));
    delete solid;
}

TEST(PolyhedralBoundedSolidDebugPainterTest, given_markedEdge_when_edgesPainted_then_itIsWider)
{
    // 1. Arrange
    PolyhedralBoundedSolid* solid = createCube();
    Gizmo3DDrawList list;

    solid->getEdgesList().get(0)->debugColor = ColorRgb(0, 1, 0);

    // Action
    PolyhedralBoundedSolidDebugPainter::paintEdges(&list, solid);

    // Assert
    ASSERT_EQ(list.getPrimitives().size(), 2);
    EXPECT_EQ(list.getPrimitives().get(0).getLineWidth(),
        PolyhedralBoundedSolidDebugPainter::MARKED_EDGE_LINE_WIDTH);
    EXPECT_EQ(list.getPrimitives().get(0).getNumberOfVertices(), 2);
    EXPECT_EQ(list.getPrimitives().get(1).getNumberOfVertices(), 11 * 2);
    delete solid;
}

TEST(PolyhedralBoundedSolidDebugPainterTest, given_cube_when_verticesPainted_then_eightRedPoints)
{
    // 1. Arrange
    PolyhedralBoundedSolid* solid = createCube();
    Gizmo3DDrawList list;

    // Action
    PolyhedralBoundedSolidDebugPainter::paintVertices(&list, solid);

    // Assert
    ASSERT_EQ(list.getPrimitives().size(), 1);
    const Gizmo3DDrawList::Primitive& points = list.getPrimitives().get(0);
    EXPECT_EQ(points.getKind(), Gizmo3DDrawList::Kind::POINTS);
    EXPECT_EQ(points.getNumberOfVertices(), 8);
    EXPECT_EQ(points.getPointSize(),
        PolyhedralBoundedSolidDebugPainter::VERTEX_POINT_SIZE);
    EXPECT_EQ(points.getDepthBias(),
        PolyhedralBoundedSolidDebugPainter::POINTS_DEPTH_BIAS);
    delete solid;
}

TEST(PolyhedralBoundedSolidDebugPainterTest, given_cube_when_vertexNormalsPainted_then_oneSegmentPerHalfEdgeAlongTheFaceNormal)
{
    // 1. Arrange
    PolyhedralBoundedSolid* solid = createCube();
    Gizmo3DDrawList list;

    // Action
    PolyhedralBoundedSolidDebugPainter::paintVertexNormals(&list, solid);

    // Assert
    ASSERT_GE(list.getPrimitives().size(), 1);
    const Gizmo3DDrawList::Primitive& normals = list.getPrimitives().get(0);
    EXPECT_EQ(normals.getNumberOfVertices(), 6 * 4 * 2);
    EXPECT_TRUE(sameColor(normals.getColor(0),
        PolyhedralBoundedSolidDebugPainter::NORMAL_COLOR));
    double length =
        normals.getVertex(1).subtract(normals.getVertex(0)).length();
    EXPECT_NEAR(length,
        PolyhedralBoundedSolidDebugPainter::NORMAL_LINE_LENGTH * 0.99, EPS);
    delete solid;
}

TEST(PolyhedralBoundedSolidDebugPainterTest, given_validCube_when_degenerateFacesPainted_then_nothingIsAdded)
{
    // 1. Arrange
    PolyhedralBoundedSolid* solid = createCube();
    Gizmo3DDrawList list;

    // Action
    PolyhedralBoundedSolidDebugPainter::paintDegenerateFaces(&list, solid);

    // Assert
    EXPECT_EQ(list.getPrimitives().size(), 0);
    EXPECT_FALSE(PolyhedralBoundedSolidDebugPainter::isDrawnAsBoundaryOnly(
        solid->getPolygonsList().get(0)));
    delete solid;
}

TEST(PolyhedralBoundedSolidDebugPainterTest, given_oneFace_when_faceBoundariesPainted_then_curvedArrowsInItsColor)
{
    // 1. Arrange
    PolyhedralBoundedSolid* solid = createCube();
    Gizmo3DDrawList list;

    // Action
    PolyhedralBoundedSolidDebugPainter::paintFaceBoundaries(&list, solid, 2);

    // Assert
    ASSERT_EQ(list.getPrimitives().size(), 1);
    const Gizmo3DDrawList::Primitive& arrows = list.getPrimitives().get(0);
    EXPECT_EQ(arrows.getLineWidth(),
        PolyhedralBoundedSolidDebugPainter::SELECTED_FACE_LINE_WIDTH);
    EXPECT_TRUE(sameColor(arrows.getColor(0),
        PolyhedralBoundedSolidDebugPainter::colorForFaceIndex(2)));
    // Each of the 4 half edges is a curved arrow of several segments
    EXPECT_GT(arrows.getNumberOfVertices(), 4 * 2);
    delete solid;
}

TEST(PolyhedralBoundedSolidDebugPainterTest, given_allFaces_when_faceBoundariesPainted_then_eachFaceHasItsColor)
{
    // 1. Arrange
    PolyhedralBoundedSolid* solid = createCube();
    Gizmo3DDrawList list;

    // Action
    PolyhedralBoundedSolidDebugPainter::paintFaceBoundaries(&list, solid, -1);

    // Assert
    ASSERT_EQ(list.getPrimitives().size(), 1);
    const Gizmo3DDrawList::Primitive& arrows = list.getPrimitives().get(0);
    EXPECT_EQ(arrows.getLineWidth(),
        PolyhedralBoundedSolidDebugPainter::FACE_LINE_WIDTH);
    EXPECT_TRUE(sameColor(arrows.getColor(0),
        PolyhedralBoundedSolidDebugPainter::colorForFaceIndex(0)));
    EXPECT_TRUE(sameColor(arrows.getColor(arrows.getNumberOfVertices() - 1),
        PolyhedralBoundedSolidDebugPainter::colorForFaceIndex(5)));
    delete solid;
}

TEST(PolyhedralBoundedSolidDebugPainterTest, given_noCamera_when_edgeVisibilityPainted_then_allEdgesAreVisible)
{
    // 1. Arrange
    PolyhedralBoundedSolid* solid = createCube();
    Gizmo3DDrawList list;

    // Action
    PolyhedralBoundedSolidDebugPainter::paintEdgeVisibility(&list, solid,
        nullptr, -1);

    // Assert
    ASSERT_EQ(list.getPrimitives().size(), 1);
    const Gizmo3DDrawList::Primitive& edges = list.getPrimitives().get(0);
    EXPECT_EQ(edges.getNumberOfVertices(), 12 * 2);
    EXPECT_TRUE(sameColor(edges.getColor(0),
        PolyhedralBoundedSolidDebugPainter::VISIBLE_EDGE_COLOR));
    delete solid;
}

TEST(PolyhedralBoundedSolidDebugPainterTest, given_camera_when_edgeVisibilityPainted_then_edgesAreHiddenContourOrVisible)
{
    // 1. Arrange
    PolyhedralBoundedSolid* solid = createCube();
    Gizmo3DDrawList list;
    Camera camera;
    int hidden = 0;
    int contour = 0;
    int visible = 0;

    initCamera(camera);

    // Action
    PolyhedralBoundedSolidDebugPainter::paintEdgeVisibility(&list, solid,
        &camera, -1);

    // Assert
    for ( long k = 0; k < list.getPrimitives().size(); k++ ) {
        const Gizmo3DDrawList::Primitive& p = list.getPrimitives().get(k);
        for ( int i = 0; i < p.getNumberOfVertices(); i += 2 ) {
            const ColorRgb& c = p.getColor(i);
            if ( sameColor(c,
                     PolyhedralBoundedSolidDebugPainter::HIDDEN_EDGE_COLOR) ) {
                hidden++;
            }
            else if ( sameColor(c,
                     PolyhedralBoundedSolidDebugPainter::CONTOUR_EDGE_COLOR) ) {
                contour++;
            }
            else {
                visible++;
            }
        }
    }
    // Seen from the side of a corner: 3 faces in front, 3 behind
    EXPECT_EQ(hidden + contour + visible, 12);
    EXPECT_EQ(hidden, 3);
    EXPECT_EQ(contour, 6);
    EXPECT_EQ(visible, 3);
    delete solid;
}

TEST(PolyhedralBoundedSolidDebugPainterTest, given_oneEdgeAndCamera_when_edgeVisibilityPainted_then_faceNormalsAndSamplesAreAdded)
{
    // 1. Arrange
    PolyhedralBoundedSolid* solid = createCube();
    Gizmo3DDrawList list;
    Camera camera;

    initCamera(camera);
    int edge = findVisibleEdge(solid, &camera);

    // Action
    PolyhedralBoundedSolidDebugPainter::paintEdgeVisibility(&list, solid,
        &camera, edge);

    // Assert
    int segments = 0;
    int samples = 0;
    for ( long k = 0; k < list.getPrimitives().size(); k++ ) {
        const Gizmo3DDrawList::Primitive& p = list.getPrimitives().get(k);
        if ( p.getKind() == Gizmo3DDrawList::Kind::LINES ) {
            segments += p.getNumberOfVertices() / 2;
        }
        else {
            samples += p.getNumberOfVertices();
        }
    }
    // The edge and the normals of its two faces
    EXPECT_EQ(segments, 3);
    EXPECT_EQ(samples, PolyhedralBoundedSolidDebugPainter::EDGE_SAMPLES);
    delete solid;
}

TEST(PolyhedralBoundedSolidDebugPainterTest, given_configurationWithEverything_when_painted_then_overlaysInOrder)
{
    // 1. Arrange
    PolyhedralBoundedSolid* solid = createCube();
    Gizmo3DDrawList list;
    RendererConfiguration quality;

    quality.setWires(true);
    quality.setPoints(true);
    quality.setNormals(true);
    quality.setBoundingVolume(true);
    quality.setSelectionCorners(true);

    // Action
    PolyhedralBoundedSolidDebugPainter::paint(&list, solid, &quality);

    // Assert
    // Edges, vertices, normals, then the box and the corners share the
    // width and bias of the normals
    ASSERT_EQ(list.getPrimitives().size(), 3);
    EXPECT_EQ(list.getPrimitives().get(0).getDepthBias(),
        PolyhedralBoundedSolidDebugPainter::WIREFRAME_DEPTH_BIAS);
    EXPECT_EQ(list.getPrimitives().get(1).getKind(),
        Gizmo3DDrawList::Kind::POINTS);
    const Gizmo3DDrawList::Primitive& marks = list.getPrimitives().get(2);
    EXPECT_EQ(marks.getNumberOfVertices(), 6 * 4 * 2 + 12 * 2 + 8 * 3 * 2);
    EXPECT_TRUE(sameColor(marks.getColor(6 * 4 * 2),
        quality.getBoundingVolumeColor()));
    delete solid;
}
