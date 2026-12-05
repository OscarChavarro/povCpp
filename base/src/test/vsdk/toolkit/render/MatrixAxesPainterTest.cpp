#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/render/MatrixAxesPainter.h"
#include "vsdk/toolkit/render/gizmo/Gizmo3DDrawList.h"

/*
C++ counterpart of Java's `MatrixAxesPainterTest`.
*/
namespace {

const double EPS = 1.0e-9;

}

TEST(MatrixAxesPainterTest, given_scaledAndTranslatedMatrix_when_painted_then_areItsAxesFromItsTranslation)
{
    // 1. Arrange
    Matrix4x4d a = Matrix4x4d().translation(1, 2, 3)
        .multiply(Matrix4x4d().scale(2, 3, 4));
    Gizmo3DDrawList list;

    // Action
    MatrixAxesPainter::paint(&list, a);

    // Assert
    ASSERT_EQ(list.getPrimitives().size(), 1);
    const Gizmo3DDrawList::Primitive& axes = list.getPrimitives().get(0);
    EXPECT_EQ(axes.getNumberOfVertices(), 3 * 2);
    for ( int i = 0; i < 3; i++ ) {
        EXPECT_NEAR(axes.getVertex(2*i).x(), 1, EPS);
        EXPECT_NEAR(axes.getVertex(2*i).y(), 2, EPS);
        EXPECT_NEAR(axes.getVertex(2*i).z(), 3, EPS);
    }
    EXPECT_NEAR(axes.getVertex(1).x(), 3, EPS);
    EXPECT_NEAR(axes.getVertex(3).y(), 5, EPS);
    EXPECT_NEAR(axes.getVertex(5).z(), 7, EPS);
    EXPECT_EQ(axes.getColor(0).distance(MatrixAxesPainter::X_COLOR), 0.0);
    EXPECT_EQ(axes.getColor(2).distance(MatrixAxesPainter::Y_COLOR), 0.0);
    EXPECT_EQ(axes.getColor(4).distance(MatrixAxesPainter::Z_COLOR), 0.0);
}
