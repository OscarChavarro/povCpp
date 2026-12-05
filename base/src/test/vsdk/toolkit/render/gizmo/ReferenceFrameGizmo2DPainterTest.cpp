#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/common/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/gui/gizmo/ReferenceFrameGizmo.h"
#include "vsdk/toolkit/render/gizmo/ReferenceFrameGizmo2DPainter.h"
#include "vsdk/toolkit/render/gizmo/ReferenceFrameGizmo3DPainter.h"
#include "GizmoPainterFixtures.h"

/*
C++ counterpart of Java's `ReferenceFrameGizmo2DPainterTest`.
*/
namespace {
const double EPS = 1.0e-9;
}

TEST(ReferenceFrameGizmo2DPainterTest, given_gizmo_when_painted3D_then_hasOneStripForEachAxis)
{
    // 1. Arrange
    ReferenceFrameGizmo gizmo;
    Gizmo3DDrawList list;
    Gizmo3DDrawList hidden;

    // Action
    ReferenceFrameGizmo3DPainter::paint(&list, &gizmo, Matrix4x4d());
    gizmo.setVisible(false);
    ReferenceFrameGizmo3DPainter::paint(&hidden, &gizmo, Matrix4x4d());

    // Assert
    const int axes = ReferenceFrameGizmo::NUMBER_OF_AXES;
    ASSERT_EQ(list.getPrimitives().size(), axes);
    for ( int axis = 0; axis < ReferenceFrameGizmo::NUMBER_OF_AXES; axis++ ) {
        const Gizmo3DDrawList::Primitive& p = list.getPrimitives().get(axis);
        EXPECT_EQ(p.getKind(), Gizmo3DDrawList::Kind::TRIANGLE_STRIP);
        EXPECT_EQ(p.getColor(0).distance(gizmo.getAxisColor(axis)), 0.0);
    }
    EXPECT_EQ(hidden.getPrimitives().size(), 0);
}

TEST(ReferenceFrameGizmo2DPainterTest, given_gizmo_when_areaProjectionCalculated_then_itsSquareCoversTheLowerLeftCorner)
{
    // 1. Arrange
    ReferenceFrameGizmo gizmo;

    // Action
    Matrix4x4d m = ReferenceFrameGizmo2DPainter::calculateAreaProjection(
        &gizmo, 640, 320);

    // Assert
    Vector3Dd lowerLeft = m.multiply(Vector3Dd(-1, -1, 0));
    Vector3Dd upperRight = m.multiply(Vector3Dd(1, 1, 0));
    double size = gizmo.getSizeInPixels();
    EXPECT_NEAR(lowerLeft.x(), -1.0, EPS);
    EXPECT_NEAR(lowerLeft.y(), -1.0, EPS);
    EXPECT_NEAR((upperRight.x() + 1) / 2 * 640, size, EPS);
    EXPECT_NEAR((upperRight.y() + 1) / 2 * 320, size, EPS);
}

TEST(ReferenceFrameGizmo2DPainterTest, given_gizmo_when_painted2D_then_axesAreInItsAreaAndLabelsAtTheirEnds)
{
    // 1. Arrange
    ReferenceFrameGizmo gizmo;
    Gizmo2DDrawList list;
    Matrix4x4d cameraRotation;
    ViewportElementScaler scaler;
    int size = gizmo.getSizeInPixels();

    GizmoPainterFixtures::initScaler(scaler);

    // Action
    ReferenceFrameGizmo2DPainter::paint(&list, &gizmo, cameraRotation, 640,
                                        480, &scaler);

    // Assert
    int labels = 0;
    Matrix4x4d orientation = gizmo.estimateOrientation(cameraRotation);
    java::ArrayList<Gizmo2DDrawList::Primitive> primitives =
        list.getPrimitivesInDrawingOrder();
    for ( long k = 0; k < primitives.size(); k++ ) {
        const Gizmo2DDrawList::Primitive& p = primitives.get(k);
        if ( p.getKind() == Gizmo2DDrawList::Kind::LABEL ) {
            int axis = labels++;
            Vector3Dd end = orientation.multiply(gizmo.getLabelPosition(axis));
            EXPECT_TRUE(p.getText().equals(gizmo.getAxisLabel(axis)));
            EXPECT_NEAR(p.getX(0), (end.x() + 1) * size / 2, EPS);
            EXPECT_NEAR(p.getY(0), 480 - (end.y() + 1) * size / 2, EPS);
            continue;
        }
        // The strips are as wide as the lines, around the axes
        double margin = gizmo.getLineWidth();
        for ( int i = 0; i < p.getNumberOfVertices(); i++ ) {
            EXPECT_GE(p.getX(i), -margin);
            EXPECT_LE(p.getX(i), size + margin);
            EXPECT_GE(p.getY(i), 480 - size - margin);
            EXPECT_LE(p.getY(i), 480 + margin);
        }
    }
    const int axes = ReferenceFrameGizmo::NUMBER_OF_AXES;
    EXPECT_EQ(labels, axes);
}
