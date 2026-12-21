#include <gtest/gtest.h>

#include "vsdk/toolkit/environment/geometry/doom/DoomBspLeafTestFixtures.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMap.h"

/**
The tests of DoomMap, with their helpers.
*/
class DoomMapTest : public ::testing::Test
{
  protected:
    /**
    Two square rooms side by side, joined by a two-sided line at x = 64:

    5 ------- 4 ------- 3
    |  left   |  right  |
    | sector 0| sector 1|
    0 ------- 1 ------- 2

    The middle line goes from vertex 1 up to vertex 4, so its front (right)
    side faces the right room. The BSP has one node, the middle line.
    */
    static DoomMap twoRooms();
};

DoomMap DoomMapTest::twoRooms()
{
    java::ArrayList<Vector2Di> vertices;
    vertices.add(Vector2Di(0, 0));
    vertices.add(Vector2Di(64, 0));
    vertices.add(Vector2Di(128, 0));
    vertices.add(Vector2Di(128, 128));
    vertices.add(Vector2Di(64, 128));
    vertices.add(Vector2Di(0, 128));
    java::ArrayList<DoomSector> sectors;
    sectors.add(DoomSector(0, 128, java::String("FLOOR4_8"), java::String("F_SKY1"), 160, 0, 0));
    sectors.add(DoomSector(-16, 96, java::String("NUKAGE1"), java::String("CEIL3_5"), 255, 7, 3));
    java::ArrayList<DoomLineSide> sides;
    sides.add(DoomLineSide(Vector2Di(0, 0), java::String("-"), java::String("STEP1"), java::String("-"), 1));
    sides.add(DoomLineSide(Vector2Di(8, -4), java::String("-"), java::String("-"), java::String("-"), 0));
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
    java::ArrayList<short> blockWords;
    const short words[] = { 0, 0, 1, 1, 5, 0, 0, -1 };
    for (int i = 0; i < 8; i++)
    {
        blockWords.add(words[i]);
    }
    java::ArrayList<unsigned char> rejectBytes;
    rejectBytes.add(0x06);
    return DoomMap(java::String("E1M1"), DoomSkyBackground(java::String("F_SKY1"), java::String("SKY1")), vertices,
                   sectors, sides, lines, segs, subSectors, nodes, DoomLineBlockGrid(blockWords),
                   DoomSectorReachRejectionTable(2, rejectBytes));
}

TEST_F(DoomMapTest, TheLeafOfALineSegmentIsTheOneWhoseRangeHasIt)
{
    // Arrange
    const DoomMap map = DoomBspLeafTestFixtures::splitLines();

    // Action and assert
    EXPECT_EQ(0, map.getLineSegmentLeaf(0));
    EXPECT_EQ(0, map.getLineSegmentLeaf(2));
    EXPECT_EQ(1, map.getLineSegmentLeaf(3));
    EXPECT_EQ(1, map.getLineSegmentLeaf(5));
    EXPECT_EQ(-1, map.getLineSegmentLeaf(6));
}

TEST_F(DoomMapTest, TheLineSegmentOfASideAtAPointIsTheOneThatHoldsItsProjection)
{
    // Arrange
    const DoomMap split = DoomBspLeafTestFixtures::splitLines();
    const DoomMap rooms = twoRooms();

    // Action and assert: the halves of the line 0, a point beyond its end, the two sides of a line, and no seg
    EXPECT_EQ(5, split.findLineSegment(0, 0, 20.0, 120.0));
    EXPECT_EQ(0, split.findLineSegment(0, 0, 100.0, 120.0));
    EXPECT_EQ(0, split.findLineSegment(0, 0, 140.0, 128.0));
    EXPECT_EQ(3, split.findLineSegment(2, 0, 10.0, 4.0));
    EXPECT_EQ(0, rooms.findLineSegment(0, 0, 70.0, 64.0));
    EXPECT_EQ(1, rooms.findLineSegment(0, 1, 60.0, 64.0));
    EXPECT_EQ(-1, split.findLineSegment(0, 1, 20.0, 120.0));
}

TEST_F(DoomMapTest, KeepsTheLists)
{
    // Action
    const DoomMap map = twoRooms();

    // Assert
    EXPECT_STREQ(map.getName().c_str(), "E1M1");
    EXPECT_STREQ(map.getSkyBackground().getTexture().c_str(), "SKY1");
    EXPECT_EQ(map.getVertices().size(), 6);
    EXPECT_EQ(map.getVertices().get(3), Vector2Di(128, 128));
    EXPECT_EQ(map.getSectors().get(1).getFloorHeight(), -16);
    EXPECT_STREQ(map.getSectors().get(1).getFloorFlat().c_str(), "NUKAGE1");
    EXPECT_EQ(map.getSectors().get(1).getTag(), 3);
    EXPECT_EQ(map.getLineSides().get(1).getTextureOffset(), Vector2Di(8, -4));
    EXPECT_STREQ(map.getLineSides().get(0).getLowerTexture().c_str(), "STEP1");
    EXPECT_EQ(map.getLines().get(0).getBackSide(), 1);
    EXPECT_EQ(map.getLineSegments().get(1).getAngle(), -0x4000);
    EXPECT_EQ(map.getLeaves().get(1).getFirstLineSegment(), 1);
    EXPECT_EQ(map.getNodes().size(), 1);
    EXPECT_EQ(map.getLineBlockGrid().getColumns(), 1);
    EXPECT_EQ(map.getSectorReachRejectionTable().getSectorCount(), 2);
}

TEST_F(DoomMapTest, SectorsOfSegsAndSubSectors)
{
    // Arrange
    const DoomMap map = twoRooms();

    // Assert: seg 0 runs along the front side, seg 1 along the back side
    EXPECT_EQ(map.getLineSegmentFrontSector(0), 1);
    EXPECT_EQ(map.getLineSegmentBackSector(0), 0);
    EXPECT_EQ(map.getLineSegmentFrontSector(1), 0);
    EXPECT_EQ(map.getLineSegmentBackSector(1), 1);
    EXPECT_EQ(map.getLeafSector(0), 1);
    EXPECT_EQ(map.getLeafSector(1), 0);
}

TEST_F(DoomMapTest, OneSidedLineHasNoBackSector)
{
    // Arrange
    java::ArrayList<DoomLineSide> sides;
    sides.add(DoomLineSide(Vector2Di(), java::String("-"), java::String("-"), java::String("STARTAN3"), 0));
    java::ArrayList<DoomLine> lines;
    lines.add(DoomLine(0, 1, 1, 0, 0, 0, DoomLineSideIndexUtil::getIndex(DoomLineSideIndex::NO_SIDE)));
    java::ArrayList<DoomBspLineSegment> segs;
    segs.add(DoomBspLineSegment(0, 1, 0, 0, 0, 0));
    const DoomMap map(java::String("MAP01"), DoomSkyBackground(), java::ArrayList<Vector2Di>(),
                      java::ArrayList<DoomSector>(), sides, lines, segs, java::ArrayList<DoomBspLeaf>(),
                      java::ArrayList<DoomBspNode>(), DoomLineBlockGrid(), DoomSectorReachRejectionTable());

    // Assert
    EXPECT_EQ(map.getLineSegmentFrontSector(0), 0);
    EXPECT_EQ(map.getLineSegmentBackSector(0), DoomMap::NO_SECTOR);
}

TEST_F(DoomMapTest, SubSectorAtWalksTheBsp)
{
    // Arrange
    const DoomMap map = twoRooms();

    // Assert
    EXPECT_EQ(map.leafAt(Vector2Di(100, 50)), 0);
    EXPECT_EQ(map.leafAt(Vector2Di(10, 50)), 1);
    EXPECT_EQ(map.leafAt(Vector2Di(64, 50)), 1);
}

TEST_F(DoomMapTest, SubSectorAtWithoutNodes)
{
    // Arrange
    const DoomMap map(java::String("MAP01"), DoomSkyBackground(), java::ArrayList<Vector2Di>(),
                      java::ArrayList<DoomSector>(), java::ArrayList<DoomLineSide>(), java::ArrayList<DoomLine>(),
                      java::ArrayList<DoomBspLineSegment>(), java::ArrayList<DoomBspLeaf>(),
                      java::ArrayList<DoomBspNode>(), DoomLineBlockGrid(), DoomSectorReachRejectionTable());

    // Assert
    EXPECT_EQ(map.leafAt(Vector2Di(1000, -1000)), 0);
}

TEST_F(DoomMapTest, VertexBoundsHoldAllTheVertices)
{
    // Action
    const Bounds2Di bounds = twoRooms().calculateVertexBounds();

    // Assert
    EXPECT_EQ(bounds, Bounds2Di(Vector2Di(0, 0), Vector2Di(128, 128)));
}

TEST_F(DoomMapTest, VertexBoundsWithoutVertices)
{
    // Arrange
    const DoomMap map(java::String("MAP01"), DoomSkyBackground(), java::ArrayList<Vector2Di>(),
                      java::ArrayList<DoomSector>(), java::ArrayList<DoomLineSide>(), java::ArrayList<DoomLine>(),
                      java::ArrayList<DoomBspLineSegment>(), java::ArrayList<DoomBspLeaf>(),
                      java::ArrayList<DoomBspNode>(), DoomLineBlockGrid(), DoomSectorReachRejectionTable());

    // Assert
    EXPECT_EQ(map.calculateVertexBounds(), Bounds2Di());
}
