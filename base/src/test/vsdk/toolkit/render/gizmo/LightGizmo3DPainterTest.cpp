#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/light/PointLight.h"
#include "vsdk/toolkit/gui/gizmo/LightGizmoOmniBillboard.h"
#include "vsdk/toolkit/gui/gizmo/LightGizmoStyle.h"
#include "vsdk/toolkit/media/Calligraphic2DBuffer.h"
#include "vsdk/toolkit/render/gizmo/Gizmo3DDrawList.h"
#include "vsdk/toolkit/render/gizmo/LightGizmo3DPainter.h"

/*
C++ counterpart of Java's `LightGizmo3DPainterTest`.
*/
namespace {

const double EPS = 1.0e-9;
const int WIDTH = 400;
const int HEIGHT = 200;

PointLight createLight()
{
    return PointLight(Vector3Dd(1, 2, 3), ColorRgb(0.5, 0.25, 1));
}

}

TEST(LightGizmo3DPainterTest, given_lightWithoutCamera_when_painted_then_isACrossOfItsEmission)
{
    // 1. Arrange
    PointLight light = createLight();
    Gizmo3DDrawList list;
    double d = LightGizmoOmniBillboard::calculateWorldHalfSize(nullptr,
        light.getPosition(), WIDTH, HEIGHT) * 2;

    // Action
    LightGizmo3DPainter::paint(&list, &light, nullptr,
        LightGizmoStyle::OMNI_BILLBOARD, false, WIDTH, HEIGHT, 2);

    // Assert
    ASSERT_EQ(list.getPrimitives().size(), 1);
    const Gizmo3DDrawList::Primitive& cross = list.getPrimitives().get(0);
    EXPECT_EQ(cross.getNumberOfVertices(), 3 * 2);
    EXPECT_EQ(cross.getLineWidth(), LightGizmo3DPainter::LINE_WIDTH);
    EXPECT_EQ(cross.getColor(0).distance(light.getEmission()), 0.0);
    EXPECT_NEAR(cross.getVertex(0).x(), 1 - d, EPS);
    EXPECT_NEAR(cross.getVertex(1).x(), 1 + d, EPS);
    EXPECT_NEAR(cross.getVertex(3).y(), 2 + d, EPS);
    EXPECT_NEAR(cross.getVertex(5).z(), 3 + d, EPS);
}

TEST(LightGizmo3DPainterTest, given_selectedLight_when_painted_then_isWiderAndOfTheSelectionColor)
{
    // 1. Arrange
    PointLight light = createLight();
    Camera camera;
    Gizmo3DDrawList list;

    // Action
    LightGizmo3DPainter::paint(&list, &light, &camera,
        LightGizmoStyle::CROSS, true, WIDTH, HEIGHT, 1);

    // Assert
    const Gizmo3DDrawList::Primitive& cross = list.getPrimitives().get(0);
    EXPECT_EQ(cross.getNumberOfVertices(), 3 * 2);
    EXPECT_EQ(cross.getLineWidth(), LightGizmo3DPainter::SELECTED_LINE_WIDTH);
    EXPECT_EQ(cross.getColor(0).distance(LightGizmo3DPainter::SELECTED_COLOR), 0.0);
}

TEST(LightGizmo3DPainterTest, given_cameraAndBillboardStyle_when_painted_then_isThePatternFacingTheCamera)
{
    // 1. Arrange
    PointLight light = createLight();
    Camera camera;
    Gizmo3DDrawList list;
    int lines = LightGizmoOmniBillboard::createLinePattern().getNumLines();

    // Action
    LightGizmo3DPainter::paint(&list, &light, &camera,
        LightGizmoStyle::OMNI_BILLBOARD, false, WIDTH, HEIGHT, 1);

    // Assert
    const Gizmo3DDrawList::Primitive& pattern = list.getPrimitives().get(0);
    EXPECT_EQ(pattern.getNumberOfVertices(), lines * 2);
    Vector3Dd front = camera.getFront().normalized();
    for ( int i = 0; i < pattern.getNumberOfVertices(); i++ ) {
        Vector3Dd v = pattern.getVertex(i).subtract(light.getPosition());
        EXPECT_NEAR(v.dotProduct(front), 0, 1.0e-6);
    }
}

TEST(LightGizmo3DPainterTest, given_center_when_crossPainted_then_threeAxisSegmentsOfTheHalfSize)
{
    // 1. Arrange
    Gizmo3DDrawList list;
    ColorRgb color(0.2, 0.4, 0.6);

    // Action
    LightGizmo3DPainter::paintCross(&list, Vector3Dd(1, 2, 3), 0.1, color,
        LightGizmo3DPainter::LINE_WIDTH);

    // Assert
    const Gizmo3DDrawList::Primitive& lines = list.getPrimitives().get(0);
    EXPECT_EQ(lines.getNumberOfVertices(), 6);
    EXPECT_NEAR(lines.getVertex(0).x(), 0.9, 1.0e-9);
    EXPECT_NEAR(lines.getVertex(3).y(), 2.1, 1.0e-9);
    EXPECT_NEAR(lines.getVertex(4).z(), 2.9, 1.0e-9);
    EXPECT_EQ(lines.getColor(5).distance(color), 0.0);
    EXPECT_EQ(lines.getLineWidth(), LightGizmo3DPainter::LINE_WIDTH);
}
