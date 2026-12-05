#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/volume/Torus.h"
#include "vsdk/toolkit/render/TorusPainter.h"
#include "vsdk/toolkit/render/gizmo/Gizmo3DDrawList.h"

/*
C++ counterpart of Java's `TorusPainterTest`.
*/
namespace {

const double EPS = 1.0e-9;

int countVertices(const Gizmo3DDrawList& list, Gizmo3DDrawList::Kind kind)
{
    int count = 0;
    const java::ArrayList<Gizmo3DDrawList::Primitive>& primitives =
        list.getPrimitives();
    for ( long i = 0; i < primitives.size(); i++ ) {
        if ( primitives.get(i).getKind() == kind ) {
            count += primitives.get(i).getNumberOfVertices();
        }
    }
    return count;
}

}

TEST(TorusPainterTest, given_torus_when_pointsPainted_then_onePointPerGridPoint)
{
    // 1. Arrange
    Torus torus(2, 0.5);
    Gizmo3DDrawList list;

    // Action
    TorusPainter::paintPoints(&list, &torus, 10, 6);

    // Assert
    EXPECT_EQ(countVertices(list, Gizmo3DDrawList::Kind::POINTS), 60);
    const Gizmo3DDrawList::Primitive& first = list.getPrimitives().get(0);
    Vector3Dd p = first.getVertex(0);
    EXPECT_NEAR(p.x(), 2.5, EPS);
    EXPECT_NEAR(p.z(), 0, EPS);
    EXPECT_EQ(first.getColor(0).distance(TorusPainter::POINT_COLOR), 0.0);
}

TEST(TorusPainterTest, given_torus_when_wiresPainted_then_twoSegmentsPerGridPoint)
{
    // 1. Arrange
    Torus torus(2, 0.5);
    Gizmo3DDrawList list;

    // Action
    TorusPainter::paintWires(&list, &torus, 10, 6);

    // Assert
    EXPECT_EQ(countVertices(list, Gizmo3DDrawList::Kind::LINES),
        10 * 6 * 2 * 2);
}

TEST(TorusPainterTest, given_torus_when_normalsPainted_then_segmentsOfNormalLengthOutwards)
{
    // 1. Arrange
    Torus torus(2, 0.5);
    Gizmo3DDrawList list;

    // Action
    TorusPainter::paintVertexNormals(&list, &torus, 10, 6);

    // Assert
    const Gizmo3DDrawList::Primitive& lines = list.getPrimitives().get(0);
    EXPECT_EQ(lines.getNumberOfVertices(), 10 * 6 * 2);
    Vector3Dd start = lines.getVertex(0);
    Vector3Dd end = lines.getVertex(1);
    EXPECT_NEAR(end.subtract(start).length(), TorusPainter::NORMAL_LENGTH,
        EPS);
    EXPECT_NEAR(end.x(), 2.5 + TorusPainter::NORMAL_LENGTH, EPS);
}
