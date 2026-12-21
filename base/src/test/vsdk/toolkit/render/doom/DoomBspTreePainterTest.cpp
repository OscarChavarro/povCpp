#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomBspTree.h"
#include "vsdk/toolkit/render/doom/DoomBspTreeLayout.h"
#include "vsdk/toolkit/render/doom/DoomBspTreePainter.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"

/*
C++ counterpart of Java's `DoomBspTreePainterTest`: a root (node 0) with two
leaves, seen at the scale 1 in a view of 200 x 100 pixels centered on the
root.
*/
namespace {

const double EPS = 1.0e-9;

DoomBspTree tree()
{
    java::ArrayList<DoomBspNode> nodes;
    nodes.add(DoomBspNode(Vector2Di(0, 0), Vector2Di(0, 64), Bounds2Di(), Bounds2Di(), 5 | DoomBspNode::LEAF_FLAG,
                          6 | DoomBspNode::LEAF_FLAG));
    return DoomBspTree(nodes);
}

java::ArrayList<Gizmo2DDrawList::Primitive> paint(const ColorRgb* const* selections, int numberOfSelections,
                                                  const ColorRgb* const* leafSelections, int numberOfLeafSelections,
                                                  double scale)
{
    const DoomBspTreeLayout layout(tree());
    Gizmo2DDrawList out;
    DoomBspTreePainter::paintTree(&out, layout, selections, numberOfSelections, leafSelections,
                                  numberOfLeafSelections, 0.0, 0.0, scale, 200.0, 100.0);
    return out.getPrimitivesInDrawingOrder();
}

java::ArrayList<Gizmo2DDrawList::Primitive> paint(const ColorRgb* const* selections, int numberOfSelections,
                                                  double scale)
{
    return paint(selections, numberOfSelections, nullptr, 0, scale);
}

}

TEST(DoomBspTreePainterTest, ArcsThenBoxesWithTheirIndexes)
{
    // Action
    const java::ArrayList<Gizmo2DDrawList::Primitive> primitives = paint(nullptr, 0, 1.0);

    // Assert: two arcs, then a frame, a fill and a text for each of the three boxes
    ASSERT_EQ(primitives.size(), 2 + 3 * 3);
    EXPECT_EQ(primitives.get(0).getKind(), Gizmo2DDrawList::Kind::LINE);
    EXPECT_NEAR(primitives.get(4).getX(0), 100.0, EPS);
    EXPECT_STREQ(primitives.get(4).getText().c_str(), "0");
    EXPECT_STREQ(primitives.get(7).getText().c_str(), "s6");
    EXPECT_STREQ(primitives.get(10).getText().c_str(), "s5");
    // The arc to the left leaf starts under the root and ends over the leaf
    EXPECT_NEAR(primitives.get(0).getY(0), 50.0 + DoomBspTreeLayout::NODE_HEIGHT / 2.0, EPS);
}

TEST(DoomBspTreePainterTest, ASelectedNodeHasAThickFrameOfItsColor)
{
    // Arrange
    const ColorRgb blue(0.0, 0.0, 1.0);
    const ColorRgb* selections[1] = { &blue };

    // Action
    const java::ArrayList<Gizmo2DDrawList::Primitive> primitives = paint(selections, 1, 1.0);

    // Assert
    const Gizmo2DDrawList::Primitive& frame = primitives.get(2);
    EXPECT_NEAR(frame.getColor().getB(), 1.0, EPS);
    EXPECT_NEAR(frame.getX(0), 100.0 - DoomBspTreeLayout::NODE_WIDTH / 2.0 - DoomBspTreePainter::SELECTION_WIDTH,
                EPS);
}

TEST(DoomBspTreePainterTest, ASelectedLeafHasAThickFrameOfItsColor)
{
    // Arrange: the leaf 6, the left child, is the second box
    const ColorRgb red(1.0, 0.0, 0.0);
    const ColorRgb* leafSelections[7] = { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, &red };

    // Action
    const java::ArrayList<Gizmo2DDrawList::Primitive> primitives = paint(nullptr, 0, leafSelections, 7, 1.0);

    // Assert: the frame of the root is not selected, the one of the leaf 6 is red and wider
    EXPECT_LT(primitives.get(2).getColor().getR(), 0.5);
    const Gizmo2DDrawList::Primitive& frame = primitives.get(5);
    EXPECT_NEAR(frame.getColor().getR(), 1.0, EPS);
    EXPECT_NEAR(frame.getX(1) - frame.getX(0), DoomBspTreeLayout::LEAF_WIDTH + 2.0 * DoomBspTreePainter::SELECTION_WIDTH,
                EPS);
}

TEST(DoomBspTreePainterTest, SmallTextsAreLeftOutAndPixelsGoBackToTheDrawing)
{
    // Action
    const java::ArrayList<Gizmo2DDrawList::Primitive> primitives = paint(nullptr, 0, 0.25);
    double point[2];
    DoomBspTreePainter::toDrawing(150.0, 50.0, 0.0, 0.0, 0.25, 200.0, 100.0, point);

    // Assert
    EXPECT_EQ(primitives.size(), 2 + 3 * 2);
    EXPECT_NEAR(point[0], 200.0, EPS);
    EXPECT_NEAR(point[1], 0.0, EPS);
}
