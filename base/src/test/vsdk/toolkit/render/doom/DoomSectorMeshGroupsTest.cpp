#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/doom/DoomMap.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapDynamicState.h"
#include "vsdk/toolkit/render/doom/DoomSectorMeshGroups.h"

/**
The tests of DoomSectorMeshGroups, with their helpers.
*/
class DoomSectorMeshGroupsTest : public ::testing::Test
{
  protected:
    /**
    A map of four sectors and nothing else: the groups only look at the sectors
    */
    static DoomMap fourSectors();

    static java::ArrayList<bool> movable(bool a, bool b, bool c, bool d);
};

DoomMap DoomSectorMeshGroupsTest::fourSectors()
{
    java::ArrayList<DoomSector> sectors;
    for (int i = 0; i < 4; i++)
    {
        sectors.add(DoomSector(0, 128, java::String("FLOOR4_8"), java::String("CEIL3_5"), 160, 0, 0));
    }
    return DoomMap(java::String("SECTORS"), DoomSkyBackground(java::String("F_SKY1"), java::String("SKY1")),
                   java::ArrayList<Vector2Di>(), sectors, java::ArrayList<DoomLineSide>(), java::ArrayList<DoomLine>(),
                   java::ArrayList<DoomBspLineSegment>(), java::ArrayList<DoomBspLeaf>(),
                   java::ArrayList<DoomBspNode>(), DoomLineBlockGrid(java::ArrayList<short>()),
                   DoomSectorReachRejectionTable(4, java::ArrayList<unsigned char>()));
}

java::ArrayList<bool> DoomSectorMeshGroupsTest::movable(bool a, bool b, bool c, bool d)
{
    java::ArrayList<bool> flags;
    flags.add(a);
    flags.add(b);
    flags.add(c);
    flags.add(d);
    return flags;
}

TEST_F(DoomSectorMeshGroupsTest, EachSectorThatMayMoveHasAGroupOfItsOwn)
{
    // Arrange
    const DoomMap map = fourSectors();
    const DoomMapDynamicState state(map);

    // Action
    const DoomSectorMeshGroups groups(state, movable(false, true, false, true));

    // Assert: the static group, and the groups of the sectors 1 and 3
    EXPECT_EQ(3, groups.getGroupCount());
    EXPECT_EQ(0, groups.getGroupOf(0));
    EXPECT_EQ(1, groups.getGroupOf(1));
    EXPECT_EQ(0, groups.getGroupOf(2));
    EXPECT_EQ(2, groups.getGroupOf(3));
}

TEST_F(DoomSectorMeshGroupsTest, AnUpdateGivesTheSectorsThatChangedOnce)
{
    // Arrange
    const DoomMap map = fourSectors();
    DoomMapDynamicState state(map);
    DoomSectorMeshGroups groups(state, movable(false, true, false, true));
    java::ArrayList<int> unchanged;
    java::ArrayList<int> changed;
    java::ArrayList<int> again;

    // Action
    const bool before = groups.update(state, unchanged);
    state.setCeilingZ(3, 64 * FixedPointDefs::FRACUNIT);
    const bool moved = groups.update(state, changed);
    const bool twice = groups.update(state, again);

    // Assert
    EXPECT_FALSE(before);
    EXPECT_EQ(0, unchanged.size());
    EXPECT_FALSE(moved);
    ASSERT_EQ(1, changed.size());
    EXPECT_EQ(3, changed.get(0));
    EXPECT_FALSE(twice);
    EXPECT_EQ(0, again.size());
    EXPECT_EQ(3, groups.getGroupCount());
}

TEST_F(DoomSectorMeshGroupsTest, ASectorThatChangesWithoutAGroupGetsOne)
{
    // Arrange
    const DoomMap map = fourSectors();
    DoomMapDynamicState state(map);
    DoomSectorMeshGroups groups(state, movable(false, true, false, false));
    java::ArrayList<int> changed;

    // Action
    state.setFloorZ(2, 8 * FixedPointDefs::FRACUNIT);
    const bool regrouped = groups.update(state, changed);

    // Assert
    EXPECT_TRUE(regrouped);
    ASSERT_EQ(1, changed.size());
    EXPECT_EQ(2, changed.get(0));
    EXPECT_EQ(3, groups.getGroupCount());
    EXPECT_EQ(2, groups.getGroupOf(2));
    EXPECT_EQ(0, groups.getGroupOf(0));
}
