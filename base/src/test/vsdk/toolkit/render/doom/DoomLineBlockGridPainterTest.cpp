#include <gtest/gtest.h>
#include <initializer_list>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomLineBlockGrid.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMap.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerPlanView.h"
#include "vsdk/toolkit/render/doom/DoomLineBlockGridPainter.h"
#include "vsdk/toolkit/render/gizmo/Gizmo3DDrawList.h"

/*
C++ counterpart of Java's `DoomLineBlockGridPainterTest`: the BLOCKMAP of two
rooms side by side, split by the two sided line 0 at x = 64, with the one
sided line 1 along their floor: 2 x 1 blocks at (0, 0), the block 0 with the
list at word 6 (its head, the lines 0 and 1) and the block 1 with the list at
word 10 (its head and the line 1), seen in a plan view of 400 x 200 pixels
where a map unit is a pixel.
*/
namespace {

const double EPS = 1.0e-6;

DoomLineBlockGrid grid()
{
    const short lump[] = { 0, 0, 2, 1, 6, 10, 0, 0, 1, -1, 0, 1, -1 };
    java::ArrayList<short> words;
    for ( int i = 0; i < 13; i++ ) {
        words.add(lump[i]);
    }
    return DoomLineBlockGrid(words);
}

DoomMap twoRooms()
{
    java::ArrayList<Vector2Di> vertices;
    vertices.add(Vector2Di(0, 0));
    vertices.add(Vector2Di(64, 0));
    vertices.add(Vector2Di(128, 0));
    vertices.add(Vector2Di(128, 128));
    vertices.add(Vector2Di(64, 128));
    vertices.add(Vector2Di(0, 128));
    java::ArrayList<DoomSector> sectors;
    sectors.add(DoomSector(0, 128, java::String("FLOOR4_8"), java::String("CEIL3_5"), 160, 0, 0));
    sectors.add(DoomSector(-16, 96, java::String("NUKAGE1"), java::String("CEIL3_5"), 255, 0, 0));
    java::ArrayList<DoomLineSide> sides;
    sides.add(DoomLineSide(Vector2Di(0, 0), java::String("-"), java::String("-"), java::String("-"), 1));
    sides.add(DoomLineSide(Vector2Di(0, 0), java::String("-"), java::String("-"), java::String("-"), 0));
    sides.add(DoomLineSide(Vector2Di(0, 0), java::String("-"), java::String("-"), java::String("STARTAN3"), 0));
    java::ArrayList<DoomLine> lines;
    lines.add(DoomLine(1, 4, 4, 0, 0, 0, 1));
    lines.add(DoomLine(0, 1, 1, 0, 0, 2, DoomLineSideIndexUtil::getIndex(DoomLineSideIndex::NO_SIDE)));
    java::ArrayList<DoomBspLineSegment> segs;
    segs.add(DoomBspLineSegment(1, 4, 0x4000, 0, 0, 0));
    segs.add(DoomBspLineSegment(4, 1, -0x4000, 0, 1, 0));
    java::ArrayList<DoomBspLeaf> subSectors;
    subSectors.add(DoomBspLeaf(1, 0));
    subSectors.add(DoomBspLeaf(1, 1));
    java::ArrayList<DoomBspNode> nodes;
    nodes.add(DoomBspNode(Vector2Di(64, 0), Vector2Di(0, 128), Bounds2Di(Vector2Di(64, 0), Vector2Di(128, 128)),
                          Bounds2Di(Vector2Di(0, 0), Vector2Di(64, 128)), 0 | DoomBspNode::LEAF_FLAG,
                          1 | DoomBspNode::LEAF_FLAG));
    return DoomMap(java::String("E1M1"), DoomSkyBackground(java::String("F_SKY1"), java::String("SKY1")), vertices,
                   sectors, sides, lines, segs, subSectors, nodes, grid(),
                   DoomSectorReachRejectionTable(2, java::ArrayList<unsigned char>()));
}

void placePlanCamera(Camera* camera)
{
    camera->updateViewportResize(400, 200);
    const double half = 100.0 * DoomViewerPlanView::FILL;
    DoomViewerPlanView::frame(camera, Vector3Dd(-half, -half, 0), Vector3Dd(half, half, 128));
    camera->updateVectors();
}

java::ArrayList<int> integers(std::initializer_list<int> values)
{
    java::ArrayList<int> list;
    for ( int value : values ) {
        list.add(value);
    }
    return list;
}

void expectColor(const Gizmo3DDrawList::Primitive& primitive, double r, double g, double b)
{
    const ColorRgb& color = primitive.getColor(0);
    EXPECT_NEAR(color.getR(), r, EPS);
    EXPECT_NEAR(color.getG(), g, EPS);
    EXPECT_NEAR(color.getB(), b, EPS);
}

void expectRows(const java::ArrayList<java::String>& rows, std::initializer_list<const char*> expected)
{
    ASSERT_EQ(rows.size(), static_cast<long>(expected.size()));
    int i = 0;
    for ( const char* row : expected ) {
        EXPECT_STREQ(rows.get(i).c_str(), row);
        i++;
    }
}

}

TEST(DoomLineBlockGridPainterTest, given_selections_when_blocksAsked_then_theyAreEveryBlockOneBlockOrThoseOfTheList)
{
    // Arrange
    const DoomLineBlockGrid blockGrid = grid();

    // Assert
    EXPECT_TRUE(DoomLineBlockGridPainter::getSelectedBlocks(blockGrid, -1, -1).equals(integers({ 0, 1 })));
    EXPECT_TRUE(DoomLineBlockGridPainter::getSelectedBlocks(blockGrid, 1, -1).equals(integers({ 1 })));
    EXPECT_TRUE(DoomLineBlockGridPainter::getSelectedBlocks(blockGrid, 5, -1).isEmpty());
    EXPECT_TRUE(DoomLineBlockGridPainter::getSelectedBlocks(blockGrid, -1, 0).equals(integers({ 0 })));
}

TEST(DoomLineBlockGridPainterTest, given_wordsOfAList_when_lineAsked_then_itIsTheWordOrNoneForTheEnd)
{
    // Arrange
    const DoomLineBlockGrid blockGrid = grid();

    // Assert
    EXPECT_EQ(DoomLineBlockGridPainter::getSelectedLine(blockGrid, 0, 0), 0);
    EXPECT_EQ(DoomLineBlockGridPainter::getSelectedLine(blockGrid, 0, 2), 1);
    EXPECT_EQ(DoomLineBlockGridPainter::getSelectedLine(blockGrid, 0, 3), -1);
    EXPECT_EQ(DoomLineBlockGridPainter::getSelectedLine(blockGrid, 0, -1), -1);
    EXPECT_FALSE(DoomLineBlockGridPainter::isOneSided(twoRooms(), 0));
    EXPECT_TRUE(DoomLineBlockGridPainter::isOneSided(twoRooms(), 1));
}

TEST(DoomLineBlockGridPainterTest, given_wholeGrid_when_hudRowsMade_then_theySayItsSizeItsBoxAndTheColors)
{
    // Action
    const java::ArrayList<java::String> rows = DoomLineBlockGridPainter::getHudRows(grid(), twoRooms(), -1, -1, -1);

    // Assert
    expectRows(rows, { "Block map: 2 x 1 blocks of 128 x 128", "from (0, 0) to (256, 128), 2 lists",
        "yellow: two sided lines", "red: one sided lines, which stop every body" });
}

TEST(DoomLineBlockGridPainterTest, given_offsetOfABlock_when_hudRowsMade_then_theySayTheBlockItsListAndItsLines)
{
    // Action
    const java::ArrayList<java::String> rows = DoomLineBlockGridPainter::getHudRows(grid(), twoRooms(), 1, -1, -1);

    // Assert
    expectRows(rows, { "Block 1: column 1, row 0, (128, 0) to (256, 128), offset 10", "list 1",
        "head 0: the engine checks the line 0 too", "one sided: 1" });
}

TEST(DoomLineBlockGridPainterTest, given_wordsOfAList_when_hudRowsMade_then_theLastRowSaysWhatTheWordIs)
{
    // Action
    const java::ArrayList<java::String> head = DoomLineBlockGridPainter::getHudRows(grid(), twoRooms(), -1, 0, 0);
    const java::ArrayList<java::String> line = DoomLineBlockGridPainter::getHudRows(grid(), twoRooms(), -1, 0, 1);
    const java::ArrayList<java::String> end = DoomLineBlockGridPainter::getHudRows(grid(), twoRooms(), -1, 0, 3);

    // Assert
    expectRows(head, { "List 0: block 0", "Block 0: column 0, row 0, (0, 0) to (128, 128), offset 6",
        "head 0: the engine checks the line 0 too", "one sided: 1", "two sided: 0",
        "word 0: 0, the head of the list, read as the line 0" });
    EXPECT_STREQ(line.get(line.size() - 1).c_str(), "word 1: line 0");
    EXPECT_STREQ(end.get(end.size() - 1).c_str(), "word 3: -1, the end of the list");
}

TEST(DoomLineBlockGridPainterTest, given_grid_when_painted_then_grayLinesBetweenBlocksAndAWhiteBorderWithTheOrigin)
{
    // Arrange
    Camera camera;
    placePlanCamera(&camera);
    Gizmo3DDrawList list;

    // Action
    DoomLineBlockGridPainter::paintGrid(&list, grid(), 128.0, &camera);

    // Assert: one line between the two columns; four sides and the square of the origin
    ASSERT_EQ(list.getPrimitives().size(), 2);
    EXPECT_EQ(list.getPrimitives().get(0).getNumberOfVertices(), 6);
    EXPECT_EQ(list.getPrimitives().get(1).getNumberOfVertices(), 4 * 6 + 6);
    expectColor(list.getPrimitives().get(0), 0.55, 0.55, 0.55);
    expectColor(list.getPrimitives().get(1), 1.0, 1.0, 1.0);
    EXPECT_NEAR(list.getPrimitives().get(0).getVertex(0).x(), 128.0, DoomLineBlockGridPainter::GRID_WIDTH);
}

TEST(DoomLineBlockGridPainterTest, given_block_when_painted_then_aVeilAndAFrameOfCyan)
{
    // Arrange
    Camera camera;
    placePlanCamera(&camera);
    Gizmo3DDrawList list;

    // Action
    DoomLineBlockGridPainter::paintBlocks(&list, grid(), integers({ 1 }), 128.0, &camera);

    // Assert
    ASSERT_EQ(list.getPrimitives().size(), 2);
    EXPECT_EQ(list.getPrimitives().get(0).getNumberOfVertices(), 6);
    EXPECT_NEAR(list.getPrimitives().get(0).getOpacity(), DoomLineBlockGridPainter::BLOCK_VEIL_OPACITY, EPS);
    EXPECT_EQ(list.getPrimitives().get(1).getNumberOfVertices(), 4 * 6);
    expectColor(list.getPrimitives().get(1), 0.0, 1.0, 1.0);
}

TEST(DoomLineBlockGridPainterTest, given_lines_when_painted_then_yellowTwoSidedRedOneSidedAndWhiteTheSelected)
{
    // Arrange
    Camera camera;
    placePlanCamera(&camera);
    Gizmo3DDrawList all;
    Gizmo3DDrawList selected;

    // Action
    DoomLineBlockGridPainter::paintLines(&all, twoRooms(), integers({ 0, 1, 7 }), -1,
        DoomLineBlockGridPainter::LINE_WIDTH, 128.0, &camera);
    DoomLineBlockGridPainter::paintLines(&selected, twoRooms(), integers({ 0, 1 }), 1,
        DoomLineBlockGridPainter::BLOCK_LINE_WIDTH, 128.0, &camera);

    // Assert: the line 7 is not a line of the map
    ASSERT_EQ(all.getPrimitives().size(), 2);
    expectColor(all.getPrimitives().get(0), 1.0, 1.0, 0.0);
    expectColor(all.getPrimitives().get(1), 1.0, 0.3, 0.25);
    ASSERT_EQ(selected.getPrimitives().size(), 2);
    expectColor(selected.getPrimitives().get(0), 1.0, 1.0, 0.0);
    expectColor(selected.getPrimitives().get(1), 1.0, 1.0, 1.0);
}
