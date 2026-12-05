#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/common/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/gui/gizmo/ScaleGizmo.h"
#include "vsdk/toolkit/render/gizmo/ScaleGizmo3DPainter.h"
#include "GizmoPainterFixtures.h"

/*
C++ counterpart of Java's `ScaleGizmo3DPainterTest`.
*/
namespace {

class ScaleGizmo3DPainterTest : public ::testing::Test {
protected:
    Camera camera;
    ScaleGizmo* gizmo;

    void SetUp() override
    {
        GizmoPainterFixtures::initCamera(camera);
        gizmo = new ScaleGizmo(&camera);
        gizmo->setTransformationMatrix(Matrix4x4d());
    }

    void TearDown() override
    {
        delete gizmo;
    }
};

}

TEST_F(ScaleGizmo3DPainterTest, given_gizmo_when_painted_then_theContourIsOneBiasedLinePrimitive)
{
    // 1. Arrange
    Gizmo3DDrawList list;

    // Action
    ScaleGizmo3DPainter::paint(&list, gizmo);

    // Assert
    EXPECT_FALSE(list.hasTranslucentPrimitives());
    EXPECT_EQ(GizmoPainterFixtures::count(list, Gizmo3DDrawList::Kind::LINES,
                                          false), 1);
    const java::ArrayList<Gizmo3DDrawList::Primitive>& primitives =
        list.getPrimitives();
    for ( long i = 0; i < primitives.size(); i++ ) {
        const Gizmo3DDrawList::Primitive& p = primitives.get(i);
        if ( p.getKind() == Gizmo3DDrawList::Kind::LINES ) {
            EXPECT_EQ(p.getNumberOfVertices(),
                      2 * (int)gizmo->buildContourSegments().size());
            EXPECT_EQ(p.getLineWidth(), gizmo->getLineWidth());
            EXPECT_EQ(p.getDepthBias(), ScaleGizmo3DPainter::CONTOUR_DEPTH_BIAS);
        }
    }
    EXPECT_GT(GizmoPainterFixtures::count(list,
        Gizmo3DDrawList::Kind::TRIANGLE_STRIP, false), 3);
}

TEST_F(ScaleGizmo3DPainterTest, given_selectedBand_when_painted_then_itsInteriorIsTranslucent)
{
    // 1. Arrange
    Gizmo3DDrawList list;

    gizmo->setPersistentSelection(ScaleGizmo::XY_GROUP);

    // Action
    ScaleGizmo3DPainter::paint(&list, gizmo);

    // Assert
    EXPECT_EQ(GizmoPainterFixtures::count(list,
        Gizmo3DDrawList::Kind::TRIANGLE_STRIP, true), 1);
    const Gizmo3DDrawList::Primitive& band =
        list.getPrimitives().get(list.getPrimitives().size() - 1);
    EXPECT_EQ(band.getOpacity(), ScaleGizmo3DPainter::HANDLE_OPACITY);
    EXPECT_EQ(band.getColor(0).distance(ScaleGizmo::HANDLE_FILL_COLOR), 0.0);
}

TEST_F(ScaleGizmo3DPainterTest, given_selectedUniformHandle_when_painted_then_itsTrianglesAreTranslucent)
{
    // 1. Arrange
    Gizmo3DDrawList list;

    gizmo->setPersistentSelection(ScaleGizmo::UNIFORM_GROUP);

    // Action
    ScaleGizmo3DPainter::paint(&list, gizmo);

    // Assert
    EXPECT_EQ(GizmoPainterFixtures::count(list,
        Gizmo3DDrawList::Kind::TRIANGLES, true), 1);
}
