#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomBspLeafBoundary.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomBspLeafPolygons.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomBspLeafTestFixtures.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomBspTree.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerPlanView.h"
#include "vsdk/toolkit/render/doom/DoomBspLeafPainter.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"
#include "vsdk/toolkit/render/gizmo/Gizmo3DDrawList.h"

/*
C++ counterpart of Java's `DoomBspLeafPainterTest`: the leaf 0 of
DoomBspLeafTestFixtures::splitRoom, the right half of the room, with its three
walls and the opening of the node 0 on x = 64, at the height 128, seen in a
plan view of 400 x 200 pixels that frames the room.
*/
namespace {

const double EPS = 1.0e-6;

void placePlanCamera(Camera* camera)
{
    camera->updateViewportResize(400, 200);
    DoomViewerPlanView::frame(camera, Vector3Dd(0, 0, 0), Vector3Dd(128, 128, 128));
    camera->updateVectors();
}

DoomBspLeafBoundary boundaryOf(const DoomMap& map, int leaf)
{
    return DoomBspLeafBoundary(map, DoomBspTree(map.getNodes()), DoomBspLeafPolygons(map).getPolygon(leaf), leaf);
}

void expectColor(const Gizmo3DDrawList::Primitive& primitive, double r, double g, double b)
{
    const ColorRgb& color = primitive.getColor(0);
    EXPECT_NEAR(color.getR(), r, EPS);
    EXPECT_NEAR(color.getG(), g, EPS);
    EXPECT_NEAR(color.getB(), b, EPS);
}

java::ArrayList<java::String> textsOf(const Gizmo2DDrawList& list)
{
    java::ArrayList<java::String> texts;
    const java::ArrayList<Gizmo2DDrawList::Primitive> primitives = list.getPrimitivesInDrawingOrder();
    for ( int i = 0; i < primitives.size(); i++ ) {
        texts.add(primitives.get(i).getText());
    }
    return texts;
}

void expectTexts(const java::ArrayList<java::String>& texts, const char* const* expected, int count)
{
    ASSERT_EQ(texts.size(), count);
    for ( int i = 0; i < count; i++ ) {
        EXPECT_STREQ(texts.get(i).c_str(), expected[i]);
    }
}

}

TEST(DoomBspLeafPainterTest, given_leafAlone_when_painted_then_dashedOpeningThenWallsWithMarks)
{
    // Arrange
    const DoomMap map = DoomBspLeafTestFixtures::splitRoom();
    Camera camera;
    placePlanCamera(&camera);
    Gizmo3DDrawList list;

    // Action
    DoomBspLeafPainter::paintLeaf(&list, map, boundaryOf(map, 0), 128.0, &camera, true);

    // Assert
    ASSERT_EQ(list.getPrimitives().size(), 2);
    const Gizmo3DDrawList::Primitive& openings = list.getPrimitives().get(0);
    const Gizmo3DDrawList::Primitive& walls = list.getPrimitives().get(1);
    EXPECT_EQ(openings.getNumberOfVertices() % 6, 0);
    EXPECT_GT(openings.getNumberOfVertices(), 6);
    EXPECT_EQ(walls.getNumberOfVertices(), 3 * 6 + 3 * 6);
    expectColor(openings, 0.0, 1.0, 1.0);
    expectColor(walls, 1.0, 1.0, 0.0);
    EXPECT_NEAR(walls.getVertex(0).z(), 128.0, EPS);
}

TEST(DoomBspLeafPainterTest, given_leafAmongOthers_when_painted_then_thinWallsWithoutMarks)
{
    // Arrange
    const DoomMap map = DoomBspLeafTestFixtures::splitRoom();
    Camera camera;
    placePlanCamera(&camera);
    Gizmo3DDrawList list;

    // Action
    DoomBspLeafPainter::paintLeaf(&list, map, boundaryOf(map, 0), 128.0, &camera, false);

    // Assert
    ASSERT_EQ(list.getPrimitives().size(), 2);
    EXPECT_EQ(list.getPrimitives().get(1).getNumberOfVertices(), 3 * 6);
}

TEST(DoomBspLeafPainterTest, given_leafAlone_when_labeled_then_nameSegsAndNode)
{
    // Arrange
    const DoomMap map = DoomBspLeafTestFixtures::splitRoom();
    Camera camera;
    placePlanCamera(&camera);
    Gizmo2DDrawList alone;
    Gizmo2DDrawList among;

    // Action
    DoomBspLeafPainter::paintLabels(&alone, map, boundaryOf(map, 0), 128.0, &camera, true);
    DoomBspLeafPainter::paintLabels(&among, map, boundaryOf(map, 0), 128.0, &camera, false);

    // Assert
    const char* const aloneTexts[] = { "s0", "0", "1", "2", "node 0" };
    const char* const amongTexts[] = { "s0" };
    expectTexts(textsOf(alone), aloneTexts, 5);
    expectTexts(textsOf(among), amongTexts, 1);
}

TEST(DoomBspLeafPainterTest, given_leaf_when_hudPainted_then_nameSegsAndOpenings)
{
    // Arrange
    const DoomMap map = DoomBspLeafTestFixtures::splitRoom();
    Gizmo2DDrawList list;

    // Action
    DoomBspLeafPainter::paintHud(&list, map, boundaryOf(map, 0));

    // Assert
    const char* const rows[] = {
        "Sub sector s0, sector 0",
        "seg 0: vertex 4 to 3, lineDef 0, front",
        "seg 1: vertex 3 to 2, lineDef 1, front",
        "seg 2: vertex 2 to 1, lineDef 2, front",
        "opening: partition of node 0"
    };
    expectTexts(textsOf(list), rows, 5);
    EXPECT_NEAR(list.getPrimitivesInDrawingOrder().get(0).getColor().getR(), 1.0, EPS);
    EXPECT_NEAR(list.getPrimitivesInDrawingOrder().get(4).getColor().getR(), 0.0, EPS);
}

TEST(DoomBspLeafPainterTest, given_selectedLineSegment_when_hudPainted_then_itsRowIsWhite)
{
    // Arrange
    const DoomMap map = DoomBspLeafTestFixtures::splitRoom();
    Gizmo2DDrawList list;

    // Action
    DoomBspLeafPainter::paintHud(&list, map, boundaryOf(map, 1), 4);

    // Assert: the rows of the segs 3, 4 and 5, with the seg 4 in white
    const java::ArrayList<Gizmo2DDrawList::Primitive> rows = list.getPrimitivesInDrawingOrder();
    EXPECT_TRUE(rows.get(2).getText().startsWith("seg 4:"));
    EXPECT_NEAR(rows.get(1).getColor().getB(), 0.0, EPS);
    EXPECT_NEAR(rows.get(2).getColor().getB(), 1.0, EPS);
    EXPECT_NEAR(rows.get(3).getColor().getB(), 0.0, EPS);
}

TEST(DoomBspLeafPainterTest, given_leaf_when_figureHeightAsked_then_floorOfItsSector)
{
    // Arrange
    const DoomMap map = DoomBspLeafTestFixtures::splitRoom();

    // Action
    const double height = DoomBspLeafPainter::getFigureHeight(map, 1);

    // Assert: the room has its floor at 0 and its ceiling at 128
    EXPECT_NEAR(height, 0.0, EPS);
}
