#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/render/gizmo/Gizmo3DDrawList.h"

/*
C++ counterpart of Java's `Gizmo3DDrawListTest`.
*/
namespace {
const ColorRgb RED(1, 0, 0);
const ColorRgb GREEN(0, 1, 0);

java::ArrayList<Vector3Dd> triangle()
{
    java::ArrayList<Vector3Dd> t;
    t.add(Vector3Dd(0, 0, 0));
    t.add(Vector3Dd(1, 0, 0));
    t.add(Vector3Dd(0, 1, 0));
    return t;
}

void expectFloats(const java::ArrayList<float>& actual, const float* expected,
                  int n)
{
    ASSERT_EQ(actual.size(), n);
    for ( int i = 0; i < n; i++ ) {
        EXPECT_EQ(actual.get(i), expected[i]) << "at " << i;
    }
}
}

TEST(Gizmo3DDrawListTest, given_opaqueAndTranslucentPrimitives_when_ordered_then_opaqueOnesGoFirst)
{
    // 1. Arrange
    Gizmo3DDrawList list;

    list.addStrip(triangle(), RED, 0.5);
    list.addFanTriangles(triangle(), RED, 1.0);
    list.addTriangles(triangle(), GREEN, 0.25);
    list.addPolygon(triangle(), GREEN, 1.0);

    // Action
    java::ArrayList<Gizmo3DDrawList::Primitive> ordered =
        list.getPrimitivesInDrawingOrder();

    // Assert
    EXPECT_TRUE(list.hasTranslucentPrimitives());
    ASSERT_EQ(ordered.size(), 4);
    EXPECT_EQ(ordered.get(0).getKind(), Gizmo3DDrawList::Kind::TRIANGLE_FAN);
    EXPECT_EQ(ordered.get(1).getKind(), Gizmo3DDrawList::Kind::TRIANGLE_FAN);
    EXPECT_EQ(ordered.get(2).getKind(), Gizmo3DDrawList::Kind::TRIANGLE_STRIP);
    EXPECT_EQ(ordered.get(3).getKind(), Gizmo3DDrawList::Kind::TRIANGLES);
    EXPECT_EQ(ordered.get(2).getOpacity(), 0.5);
    EXPECT_TRUE(ordered.get(3).isTranslucent());
}

TEST(Gizmo3DDrawListTest, given_degeneratePrimitives_when_added_then_areIgnored)
{
    // 1. Arrange
    Gizmo3DDrawList list;
    java::ArrayList<Vector3Dd> two;
    two.add(Vector3Dd(0, 0, 0));
    two.add(Vector3Dd(1, 0, 0));

    // Action
    list.addPolygon(two, RED, 1.0);
    list.addStrip(two, RED, 1.0);
    list.addFanTriangles(two, RED, 1.0);
    list.addFanAsPolygon(two, RED, 1.0);
    list.addTriangles(two, RED, 1.0);

    // Assert
    EXPECT_EQ(list.getPrimitives().size(), 0);
    EXPECT_FALSE(list.hasTranslucentPrimitives());
}

TEST(Gizmo3DDrawListTest, given_consecutiveSegments_when_added_then_sameStyleOnesShareAPrimitive)
{
    // 1. Arrange
    Gizmo3DDrawList list;
    Vector3Dd a(0, 0, 0);
    Vector3Dd b(1, 0, 0);

    // Action
    list.addSegment(a, b, RED, 2.0, -0.001);
    list.addSegment(b, a, GREEN, 2.0, -0.001);
    list.addSegment(a, b, RED, 3.0, -0.001);
    list.addTriangles(triangle(), RED, 1.0);
    list.addSegment(a, b, RED, 3.0, -0.001);

    // Assert
    const java::ArrayList<Gizmo3DDrawList::Primitive>& primitives =
        list.getPrimitives();
    ASSERT_EQ(primitives.size(), 4);
    const Gizmo3DDrawList::Primitive& first = primitives.get(0);
    EXPECT_EQ(first.getKind(), Gizmo3DDrawList::Kind::LINES);
    EXPECT_EQ(first.getNumberOfVertices(), 4);
    EXPECT_EQ(first.getLineWidth(), 2.0);
    EXPECT_EQ(first.getDepthBias(), -0.001);
    EXPECT_EQ(first.getColor(2).distance(GREEN), 0.0);
    EXPECT_EQ(primitives.get(1).getNumberOfVertices(), 2);
}

TEST(Gizmo3DDrawListTest, given_primitive_when_arraysBuilt_then_holdItsVerticesAndColors)
{
    // 1. Arrange
    Gizmo3DDrawList list;

    list.addStrip(triangle(), GREEN, 0.5);
    const Gizmo3DDrawList::Primitive& p = list.getPrimitives().get(0);

    // Action
    java::ArrayList<float> positions = p.buildPositions();
    java::ArrayList<float> rgb = p.buildRgbColors();
    java::ArrayList<float> rgba = p.buildRgbaColors();

    // Assert
    const float expectedPositions[] = {0, 0, 0, 1, 0, 0, 0, 1, 0};
    const float expectedRgb[] = {0, 1, 0, 0, 1, 0, 0, 1, 0};
    const float expectedRgba[] = {0, 1, 0, 0.5f, 0, 1, 0, 0.5f, 0, 1, 0, 0.5f};
    expectFloats(positions, expectedPositions, 9);
    expectFloats(rgb, expectedRgb, 9);
    expectFloats(rgba, expectedRgba, 12);
}

TEST(Gizmo3DDrawListTest, given_list_when_cleared_then_isEmpty)
{
    // 1. Arrange
    Gizmo3DDrawList list;

    list.addTriangles(triangle(), RED, 1.0);

    // Action
    list.clear();

    // Assert
    EXPECT_EQ(list.getPrimitives().size(), 0);
}

TEST(Gizmo3DDrawListTest, given_pointsOfTwoSizes_when_added_then_consecutiveEqualOnesShareAPrimitive)
{
    // 1. Arrange
    Gizmo3DDrawList list;
    Vector3Dd a(0, 0, 0);
    Vector3Dd b(1, 0, 0);

    // Action
    list.addPoint(a, RED, 4.0, -0.001);
    list.addPoint(b, GREEN, 4.0, -0.001);
    list.addPoint(a, RED, 2.0, -0.001);
    list.addSegment(a, b, RED, 2.0, -0.001);
    list.addPoint(b, RED, 2.0, -0.001);

    // Assert
    const java::ArrayList<Gizmo3DDrawList::Primitive>& primitives =
        list.getPrimitives();
    ASSERT_EQ(primitives.size(), 4);
    const Gizmo3DDrawList::Primitive& first = primitives.get(0);
    EXPECT_EQ(first.getKind(), Gizmo3DDrawList::Kind::POINTS);
    EXPECT_EQ(first.getNumberOfVertices(), 2);
    EXPECT_EQ(first.getPointSize(), 4.0);
    EXPECT_EQ(first.getDepthBias(), -0.001);
    EXPECT_FALSE(first.isTranslucent());
    EXPECT_EQ(first.getColor(1).distance(GREEN), 0.0);
    EXPECT_EQ(primitives.get(1).getPointSize(), 2.0);
    EXPECT_EQ(primitives.get(2).getKind(), Gizmo3DDrawList::Kind::LINES);
    EXPECT_EQ(primitives.get(3).getNumberOfVertices(), 1);
}
