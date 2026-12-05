#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/gui/gizmo/InfinitePlaneGizmo.h"
#include "vsdk/toolkit/render/gizmo/InfinitePlaneGizmo3DPainter.h"
#include "GizmoPainterFixtures.h"

/*
C++ counterpart of Java's `InfinitePlaneGizmo3DPainterTest`.
*/
TEST(InfinitePlaneGizmo3DPainterTest, given_plane_when_painted_then_isAClosedFrameOfFourWideSegments)
{
    // 1. Arrange
    InfinitePlaneGizmo gizmo;
    Camera camera;
    Gizmo3DDrawList list;

    GizmoPainterFixtures::initCamera(camera);
    gizmo.setPlane(Vector3Dd(0, 0, 0), Vector3Dd(0, 0, 1));

    // Action
    InfinitePlaneGizmo3DPainter::paint(&list, &gizmo, &camera);

    // Assert
    ASSERT_EQ(list.getPrimitives().size(), 1);
    const Gizmo3DDrawList::Primitive& frame = list.getPrimitives().get(0);
    Vector3Dd corners[4];
    ASSERT_TRUE(gizmo.buildFrameCorners(&camera, corners));
    EXPECT_EQ(frame.getKind(), Gizmo3DDrawList::Kind::LINES);
    EXPECT_EQ(frame.getNumberOfVertices(), 8);
    EXPECT_EQ(frame.getLineWidth(), InfinitePlaneGizmo3DPainter::LINE_WIDTH);
    EXPECT_EQ(frame.getColor(0).distance(InfinitePlaneGizmo::DEFAULT_FRAME_COLOR),
              0.0);
    for ( int i = 0; i < 4; i++ ) {
        EXPECT_LT(Vector3Dd::distance(frame.getVertex(2*i), corners[i]), 1e-9);
        EXPECT_LT(Vector3Dd::distance(frame.getVertex(2*i + 1),
                                      corners[(i + 1) % 4]), 1e-9);
    }
}

TEST(InfinitePlaneGizmo3DPainterTest, given_frameColorOrHiddenGizmo_when_painted_then_colorIsUsedOrNothingIsAdded)
{
    // 1. Arrange
    InfinitePlaneGizmo gizmo;
    Camera camera;
    Gizmo3DDrawList colored;
    Gizmo3DDrawList hidden;
    ColorRgb red(1, 0, 0);

    GizmoPainterFixtures::initCamera(camera);
    gizmo.setPlane(Vector3Dd(0, 0, 0), Vector3Dd(0, 0, 1));
    gizmo.setFrameColor(red);

    // Action
    InfinitePlaneGizmo3DPainter::paint(&colored, &gizmo, &camera);
    gizmo.setVisible(false);
    InfinitePlaneGizmo3DPainter::paint(&hidden, &gizmo, &camera);

    // Assert
    ASSERT_EQ(colored.getPrimitives().size(), 1);
    EXPECT_EQ(colored.getPrimitives().get(0).getColor(0).distance(red), 0.0);
    EXPECT_EQ(hidden.getPrimitives().size(), 0);
}
