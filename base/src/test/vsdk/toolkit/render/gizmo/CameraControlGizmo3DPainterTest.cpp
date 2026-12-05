#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/common/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/material/RendererConfiguration.h"
#include "vsdk/toolkit/gui/gizmo/CameraControlGizmo.h"
#include "vsdk/toolkit/render/gizmo/CameraControlGizmo2DPainter.h"
#include "vsdk/toolkit/render/gizmo/CameraControlGizmo3DPainter.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"
#include "vsdk/toolkit/render/gizmo/Gizmo3DDrawList.h"

/*
Exercises the presentation decisions of the camera control gizmo for the
renderers that draw it in 3D, and its labels. C++ counterpart of Java's
`CameraControlGizmo3DPainterTest`.
*/
namespace {

class CameraControlGizmo3DPainterTest : public ::testing::Test {
protected:
    Camera camera;
    CameraControlGizmo gizmo;

    void SetUp() override
    {
        Matrix4x4d r;
        camera.setPosition(Vector3Dd(5, -5, 5));
        CameraControlGizmo::createCameraRotation(Vector3Dd(-1, 1, -1),
            Vector3Dd(0, 0, 1), &r);
        camera.setRotation(r);
        camera.setFocusedPositionDirect(Vector3Dd(0, 0, 0));
        camera.updateVectors();
        gizmo.setCamera(&camera);
        gizmo.placeInViewport(400, 80, 20, nullptr);
    }
};

}

TEST_F(CameraControlGizmo3DPainterTest, given_gizmo_when_edgesPainted_then_areOneBiasedLinePrimitiveOfTheLineColor)
{
    // 1. Arrange
    Gizmo3DDrawList list;
    long floats = 0;

    for ( int p = 0; p < CameraControlGizmo::NUMBER_OF_PARTS; p++ ) {
        floats += gizmo.getEdgeSegments(p).size();
    }

    // Action
    CameraControlGizmo3DPainter::paintEdges(&list, &gizmo, 2.0);

    // Assert
    ASSERT_EQ(list.getPrimitives().size(), 1);
    const Gizmo3DDrawList::Primitive& edges = list.getPrimitives().get(0);
    EXPECT_EQ(edges.getKind(), Gizmo3DDrawList::Kind::LINES);
    EXPECT_EQ(edges.getNumberOfVertices(), floats / 3);
    EXPECT_EQ(edges.getLineWidth(), 2.0);
    EXPECT_EQ(edges.getDepthBias(), CameraControlGizmo3DPainter::EDGE_DEPTH_BIAS);
    EXPECT_EQ(edges.getColor(0).distance(gizmo.getLineColor()), 0.0);
}

TEST(CameraControlGizmo3DPainterQualityTest, given_partsQuality_when_created_then_isGouraudSurfacesOnly)
{
    // Action
    RendererConfiguration quality =
        CameraControlGizmo3DPainter::createPartsQuality();

    // Assert
    EXPECT_TRUE(quality.isSurfacesSet());
    EXPECT_FALSE(quality.isWiresSet());
    EXPECT_FALSE(quality.isTextureSet());
    const int gouraud = RendererConfiguration::SHADING_TYPE_GOURAUD;
    EXPECT_EQ(quality.getShadingType(), gouraud);
}

TEST_F(CameraControlGizmo3DPainterTest, given_cornerView_when_labelsPainted_then_theThreeVisibleFacesAreNamed)
{
    // 1. Arrange
    Gizmo2DDrawList list;

    // Action
    CameraControlGizmo2DPainter::paintLabels(&list, &gizmo, nullptr);

    // Assert
    java::ArrayList<Gizmo2DDrawList::Primitive> labels =
        list.getPrimitivesInDrawingOrder();
    ASSERT_EQ(labels.size(), 3);
    bool top = false;
    bool front = false;
    bool right = false;
    for ( long i = 0; i < labels.size(); i++ ) {
        top = top || labels.get(i).getText().equals("TOP");
        front = front || labels.get(i).getText().equals("FRONT");
        right = right || labels.get(i).getText().equals("RIGHT");
    }
    EXPECT_TRUE(top && front && right);
}
