#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/fixtures/SimpleCorridorSample.h"
#include "vsdk/toolkit/render/gizmo/Gizmo3DDrawList.h"

/*
C++ counterpart of Java's `SimpleCorridorSampleTest`.
*/
namespace {

const double EPS = 1.0e-9;

}

TEST(SimpleCorridorSampleTest, given_defaultCorridor_when_painted_then_tilesInColorGroups)
{
    // 1. Arrange
    SimpleCorridorSample corridor;
    Gizmo3DDrawList list;

    // Action
    corridor.paint(&list);

    // Assert
    // Floor and ceiling (room and 4 corridors each), 4 end walls and 2
    // side walls per corridor
    ASSERT_EQ(list.getPrimitives().size(), 5 + 5 + 4 + 8);
    int quads = 0;
    for ( long i = 0; i < list.getPrimitives().size(); i++ ) {
        const Gizmo3DDrawList::Primitive& p = list.getPrimitives().get(i);
        EXPECT_EQ(p.getKind(), Gizmo3DDrawList::Kind::TRIANGLES);
        EXPECT_FALSE(p.isTranslucent());
        quads += p.getNumberOfVertices() / 6;
    }
    EXPECT_EQ(quads, 2 * (6 * 6 + 4 * 20 * 6) + 4 * 4 * 6 +
        4 * (4 * 20 + 20 * 4));
    EXPECT_EQ(list.getPrimitives().get(0).getColor(0).distance(
        SimpleCorridorSample::FLOOR_COLOR), 0.0);
    EXPECT_EQ(list.getPrimitives().get(5).getColor(0).distance(
        SimpleCorridorSample::CEILING_COLOR), 0.0);
    EXPECT_EQ(list.getPrimitives().get(12).getColor(0).distance(
        SimpleCorridorSample::END_WALL_COLORS[2]), 0.0);
    EXPECT_EQ(list.getPrimitives().get(21).getColor(0).distance(
        SimpleCorridorSample::SIDE_WALL_COLOR), 0.0);
}

TEST(SimpleCorridorSampleTest, given_defaultCorridor_when_painted_then_floorTilesAreUnderTheFloorAndFaceUp)
{
    // 1. Arrange
    SimpleCorridorSample corridor;
    Gizmo3DDrawList list;

    // Action
    corridor.paint(&list);

    // Assert
    const Gizmo3DDrawList::Primitive& room = list.getPrimitives().get(0);
    const Vector3Dd& a = room.getVertex(0);
    const Vector3Dd& b = room.getVertex(1);
    const Vector3Dd& c = room.getVertex(2);
    EXPECT_NEAR(a.x(), -3 + 0.025, EPS);
    EXPECT_NEAR(a.y(), -3 + 0.025, EPS);
    EXPECT_NEAR(a.z(), -SimpleCorridorSample::ROOM_FLOOR_OFFSET, EPS);
    EXPECT_GT(b.subtract(a).crossProduct(c.subtract(a)).z(), 0);
    // The ceiling faces down, at the height of the corridor
    const Gizmo3DDrawList::Primitive& ceiling = list.getPrimitives().get(5);
    const Vector3Dd& d = ceiling.getVertex(0);
    const Vector3Dd& e = ceiling.getVertex(1);
    const Vector3Dd& f = ceiling.getVertex(2);
    EXPECT_NEAR(d.z(), corridor.getHeight() +
        SimpleCorridorSample::ROOM_FLOOR_OFFSET, EPS);
    EXPECT_LT(e.subtract(d).crossProduct(f.subtract(d)).z(), 0);
}
