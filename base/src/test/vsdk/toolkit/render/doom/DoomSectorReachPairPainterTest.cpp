#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/doom/DoomMap.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomSectorReachPair.h"
#include "vsdk/toolkit/render/doom/DoomBspLeafPainter.h"
#include "vsdk/toolkit/render/doom/DoomSectorReachPairPainter.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"

/*
C++ counterpart of Java's `DoomSectorReachPairPainterTest`: the HUD of the
cells of the REJECT matrix of two rooms side by side, split by the line
x = 64: the sector 0 at the left, the sector 1 at the right.
*/
namespace {

DoomMap twoRooms(const java::ArrayList<unsigned char>& rejectBytes)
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
    java::ArrayList<DoomLine> lines;
    lines.add(DoomLine(1, 4, 4, 0, 0, 0, 1));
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
                   sectors, sides, lines, segs, subSectors, nodes, DoomLineBlockGrid(java::ArrayList<short>()),
                   DoomSectorReachRejectionTable(2, rejectBytes));
}

java::ArrayList<unsigned char> bytes(int value)
{
    java::ArrayList<unsigned char> bytes;
    bytes.add(static_cast<unsigned char>(value));
    return bytes;
}

}

TEST(DoomSectorReachPairPainterTest, given_rejectedPair_when_hudRowsMade_then_theyNameBothSectorsAndTheSetBit)
{
    // Arrange: the bit 1 is the pair (0, 1)
    const DoomSectorReachPair pair(twoRooms(bytes(0x02)), 0, 1);

    // Action
    const java::ArrayList<java::String> rows = DoomSectorReachPairPainter::getHudRows(pair);

    // Assert
    ASSERT_EQ(rows.size(), 2);
    EXPECT_STREQ(rows.get(0).c_str(), "Reject: sector 0 to sector 1");
    EXPECT_STREQ(rows.get(1).c_str(), "bit 1: rejected, the sight is not checked");
}

TEST(DoomSectorReachPairPainterTest, given_checkedAndMissingPairs_when_hudRowsMade_then_theySayWhatTheBitIs)
{
    // Arrange
    const DoomSectorReachPair checked(twoRooms(bytes(0x02)), 1, 0);
    const DoomSectorReachPair missing(twoRooms(java::ArrayList<unsigned char>()), 1, 0);

    // Action
    const java::ArrayList<java::String> checkedRows = DoomSectorReachPairPainter::getHudRows(checked);
    const java::ArrayList<java::String> missingRows = DoomSectorReachPairPainter::getHudRows(missing);

    // Assert
    ASSERT_EQ(checkedRows.size(), 2);
    EXPECT_STREQ(checkedRows.get(0).c_str(), "Reject: sector 1 to sector 0");
    EXPECT_STREQ(checkedRows.get(1).c_str(), "bit 0: the sight is checked");
    EXPECT_STREQ(missingRows.get(1).c_str(), "no bit: the lump is shorter than the sectors need");
}

TEST(DoomSectorReachPairPainterTest, given_pair_when_hudPainted_then_itsRowsGoUnderTheNameOfTheMap)
{
    // Arrange
    const DoomSectorReachPair pair(twoRooms(bytes(0x02)), 0, 1);
    Gizmo2DDrawList list;

    // Action
    DoomSectorReachPairPainter::paintHud(&list, pair);

    // Assert: two labels, at the rows of the table of a leaf
    const java::ArrayList<Gizmo2DDrawList::Primitive> labels = list.getPrimitivesInDrawingOrder();
    ASSERT_EQ(labels.size(), 2);
    EXPECT_STREQ(labels.get(0).getText().c_str(), "Reject: sector 0 to sector 1");
    EXPECT_EQ(labels.get(0).getX(0), DoomBspLeafPainter::HUD_MARGIN);
    EXPECT_EQ(labels.get(1).getY(0), DoomBspLeafPainter::HUD_TOP + 2.0 * DoomBspLeafPainter::HUD_ROW_HEIGHT);
}
