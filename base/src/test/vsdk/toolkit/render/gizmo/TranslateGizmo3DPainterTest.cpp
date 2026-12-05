#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/common/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/environment/geometry/volume/Box.h"
#include "vsdk/toolkit/environment/geometry/volume/Cone.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/gui/gizmo/TranslateGizmo.h"
#include "vsdk/toolkit/render/gizmo/TranslateGizmo2DPainter.h"
#include "vsdk/toolkit/render/gizmo/TranslateGizmo3DPainter.h"
#include "GizmoPainterFixtures.h"

/*
C++ counterpart of Java's `TranslateGizmo3DPainterTest`.
*/
namespace {

class TranslateGizmo3DPainterTest : public ::testing::Test {
protected:
    Camera camera;
    TranslateGizmo* gizmo;

    void SetUp() override
    {
        GizmoPainterFixtures::initCamera(camera);
        gizmo = new TranslateGizmo(&camera);
        gizmo->setTransformationMatrix(Matrix4x4d());
    }

    void TearDown() override
    {
        delete gizmo;
    }
};

}

TEST_F(TranslateGizmo3DPainterTest, given_gizmo_when_painted_then_hasLinesConesAndPlaneHandles)
{
    // 1. Arrange
    Gizmo3DDrawList list;
    int lines = 0;
    int cones = 0;
    int opaqueBoxes = 0;
    int translucentBoxes = 0;

    java::ArrayList<TranslateGizmoLineSegment> segments =
        gizmo->getLineSegments();
    for ( long i = 0; i < segments.size(); i++ ) {
        Vector3Dd strip[4];
        if ( gizmo->buildLineStrip(segments.get(i), strip) ) {
            lines++;
        }
    }
    java::ArrayList<SimpleBody*>& elements = gizmo->getElements3dsmax();
    for ( long i = 0; i < elements.size(); i++ ) {
        SimpleBody* element = elements.get(i);
        if ( dynamic_cast<Cone*>(element->getGeometry()) != nullptr ) {
            cones++;
        }
        else if ( dynamic_cast<Box*>(element->getGeometry()) != nullptr ) {
            if ( element->getMaterial()->getOpacity() < 1.0 ) {
                translucentBoxes++;
            }
            else {
                opaqueBoxes++;
            }
        }
    }

    // Action
    TranslateGizmo3DPainter::paint(&list, gizmo);

    // Assert
    EXPECT_GT(lines, 0);
    EXPECT_EQ(cones, 3);
    EXPECT_EQ(GizmoPainterFixtures::count(list,
        Gizmo3DDrawList::Kind::TRIANGLE_STRIP, false), lines + opaqueBoxes);
    EXPECT_EQ(GizmoPainterFixtures::count(list,
        Gizmo3DDrawList::Kind::TRIANGLE_STRIP, true), translucentBoxes);
    // The side and the base of each cone
    EXPECT_EQ(GizmoPainterFixtures::count(list,
        Gizmo3DDrawList::Kind::TRIANGLE_FAN, false), 2 * cones);
}

TEST_F(TranslateGizmo3DPainterTest, given_gizmo_when_painted_then_theBaseOfEachConeIsDarker)
{
    // 1. Arrange
    Gizmo3DDrawList list;
    const double shade = TranslateGizmo3DPainter::CONE_BASE_SHADE;

    // Action
    TranslateGizmo3DPainter::paint(&list, gizmo);

    // Assert
    // Fans come in pairs: the side, then the base
    const java::ArrayList<Gizmo3DDrawList::Primitive>& primitives =
        list.getPrimitives();
    const Gizmo3DDrawList::Primitive* side = nullptr;
    int pairs = 0;
    for ( long i = 0; i < primitives.size(); i++ ) {
        const Gizmo3DDrawList::Primitive& p = primitives.get(i);
        if ( p.getKind() != Gizmo3DDrawList::Kind::TRIANGLE_FAN ) {
            continue;
        }
        if ( side == nullptr ) {
            side = &p;
            continue;
        }
        const ColorRgb& c = side->getColor(0);
        const ColorRgb& base = p.getColor(0);
        EXPECT_NEAR(base.r(), c.r() * shade, 1e-9);
        EXPECT_NEAR(base.g(), c.g() * shade, 1e-9);
        EXPECT_NEAR(base.b(), c.b() * shade, 1e-9);
        side = nullptr;
        pairs++;
    }
    EXPECT_EQ(pairs, 3);
}

TEST_F(TranslateGizmo3DPainterTest, given_gizmo_when_painted2D_then_projectsTheSamePrimitivesAndThreeLabels)
{
    // 1. Arrange
    Gizmo2DDrawList flat;
    Gizmo2DDrawList labels;
    Camera viewCamera;
    ViewportElementScaler scaler;
    GizmoPainterFixtures::initCamera(viewCamera);
    GizmoPainterFixtures::initScaler(scaler);

    // Action
    TranslateGizmo2DPainter::paint(&flat, gizmo, &viewCamera, &scaler);
    TranslateGizmo2DPainter::paintLabels(&labels, gizmo, &viewCamera, &scaler);

    // Assert
    EXPECT_EQ(GizmoPainterFixtures::countLabels(flat), 3);
    EXPECT_GT(flat.getPrimitivesInDrawingOrder().size(), 3);
    java::ArrayList<Gizmo2DDrawList::Primitive> texts =
        labels.getPrimitivesInDrawingOrder();
    ASSERT_EQ(texts.size(), 3);
    bool x = false;
    bool y = false;
    bool z = false;
    for ( long i = 0; i < texts.size(); i++ ) {
        x = x || texts.get(i).getText().equals("X");
        y = y || texts.get(i).getText().equals("Y");
        z = z || texts.get(i).getText().equals("Z");
    }
    EXPECT_TRUE(x && y && z);
}
