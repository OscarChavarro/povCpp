#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/doom/DoomBspLeafBoundary.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomBspLeafPolygons.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomBspLeafTestFixtures.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomBspTree.h"

/*
C++ counterpart of Java's `DoomBspLeafBoundaryTest`: the boundaries of the two
leaves of DoomBspLeafTestFixtures::splitRoom.
*/
namespace {

const double EPS = 1.0e-6;

DoomBspLeafBoundary boundaryOf(const DoomMap& map, int leaf)
{
    return DoomBspLeafBoundary(map, DoomBspTree(map.getNodes()), DoomBspLeafPolygons(map).getPolygon(leaf), leaf);
}

}

TEST(DoomBspLeafBoundaryTest, given_leafSplitByAPartition_when_bounded_then_threeWallsAndTheOpeningOfTheNode)
{
    // Arrange
    const DoomMap map = DoomBspLeafTestFixtures::splitRoom();

    // Action
    const DoomBspLeafBoundary boundary = boundaryOf(map, 0);

    // Assert
    EXPECT_EQ(boundary.getLeaf(), 0);
    ASSERT_EQ(boundary.getEdgeCount(), 4);
    int walls = 0;
    int segs = 0;
    for ( int i = 0; i < boundary.getEdgeCount(); i++ ) {
        if ( boundary.isWall(i) ) {
            walls++;
            segs |= 1 << boundary.getEdgeLineSegment(i);
            EXPECT_EQ(boundary.getEdgePartitionNode(i), DoomBspTree::NO_NODE);
        } else {
            EXPECT_EQ(boundary.getEdgeLineSegment(i), DoomBspLeafBoundary::NO_LINE_SEGMENT);
            EXPECT_EQ(boundary.getEdgePartitionNode(i), 0);
            EXPECT_NEAR(boundary.getEdgeStart(i).x, 64.0, EPS);
            EXPECT_NEAR(boundary.getEdgeEnd(i).x, 64.0, EPS);
        }
    }
    EXPECT_EQ(walls, 3);
    EXPECT_EQ(segs, 0x7);
}

TEST(DoomBspLeafBoundaryTest, given_leaf_when_bounded_then_centerIsInsideAndEdgesAreClosed)
{
    // Arrange
    const DoomMap map = DoomBspLeafTestFixtures::splitRoom();

    // Action
    const DoomBspLeafBoundary boundary = boundaryOf(map, 1);
    const Vector2Dd center = boundary.getCenter();

    // Assert
    EXPECT_NEAR(center.x, 32.0, EPS);
    EXPECT_NEAR(center.y, 64.0, EPS);
    for ( int i = 0; i < boundary.getEdgeCount(); i++ ) {
        const Vector2Dd& end = boundary.getEdgeEnd(i);
        const Vector2Dd& next = boundary.getEdgeStart((i + 1) % boundary.getEdgeCount());
        EXPECT_NEAR(end.x, next.x, EPS);
        EXPECT_NEAR(end.y, next.y, EPS);
    }
}

TEST(DoomBspLeafBoundaryTest, given_leafWithoutArea_when_bounded_then_noEdges)
{
    // Arrange
    const DoomMap map = DoomBspLeafTestFixtures::splitRoom();
    const java::ArrayList<Vector2Dd> noCorners;

    // Action
    const DoomBspLeafBoundary boundary(map, DoomBspTree(map.getNodes()), noCorners, 0);

    // Assert
    EXPECT_EQ(boundary.getEdgeCount(), 0);
    EXPECT_NEAR(boundary.getCenter().x, 0.0, EPS);
}
