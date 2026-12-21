#include <cmath>
#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/doom/DoomMap.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapDynamicState.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapThing.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapThingType.h"
#include "vsdk/toolkit/environment/scene/WalkCommand.h"
#include "vsdk/toolkit/physics/doom/DoomMapCollision.h"
#include "vsdk/toolkit/physics/doom/DoomPlayerMotion.h"
#include "vsdk/toolkit/physics/doom/DoomSceneWalker.h"

/**
The tests of DoomSceneWalker, with their helpers.
*/
class DoomSceneWalkerTest : public ::testing::Test
{
  protected:
    static constexpr int WALK = 0x19;
    static constexpr int RUN = 0x32;

    /**
    The block map of a map, with blocks of 128 units from the origin (0, 0):
    each block lists, after the line 0 as the engine writes it, the lines
    whose box touches the block
    */
    static DoomLineBlockGrid blockMapOf(const java::ArrayList<Vector2Di> &vertices,
                                        const java::ArrayList<DoomLine> &lines, int columns, int rows);

    /**
    A hall of 1024 x 1024 units split by the two sided line x = 512: the west
    room (sector 0) has its floor at 0 and its ceiling at 256, the east room
    (sector 1) its floor and its ceiling at the heights given
    */
    static DoomMap hall(int eastFloor, int eastCeiling);

    /**
    The first player at a point, facing an angle in degrees
    */
    static java::ArrayList<DoomMapThing> playerAt(int x, int y, int angle);
};

constexpr int DoomSceneWalkerTest::WALK;
constexpr int DoomSceneWalkerTest::RUN;

DoomLineBlockGrid DoomSceneWalkerTest::blockMapOf(const java::ArrayList<Vector2Di> &vertices,
                                                   const java::ArrayList<DoomLine> &lines,
                                                   int columns, int rows)
{
    java::ArrayList<short> words;
    words.add(0);
    words.add(0);
    words.add(static_cast<short>(columns));
    words.add(static_cast<short>(rows));
    for (int i = 0; i < columns * rows; i++)
    {
        words.add(0);
    }
    for (int row = 0; row < rows; row++)
    {
        for (int column = 0; column < columns; column++)
        {
            words.set(DoomLineBlockGrid::HEADER_WORDS + row * columns + column, static_cast<short>(words.size()));
            words.add(0);
            for (int i = 0; i < lines.size(); i++)
            {
                const Vector2Di &a = vertices.get(lines.get(i).getStartVertex());
                const Vector2Di &b = vertices.get(lines.get(i).getEndVertex());
                const int left = a.x() < b.x() ? a.x() : b.x();
                const int right = a.x() < b.x() ? b.x() : a.x();
                const int bottom = a.y() < b.y() ? a.y() : b.y();
                const int top = a.y() < b.y() ? b.y() : a.y();
                if (right >= column * 128 && left <= column * 128 + 128 && top >= row * 128 &&
                    bottom <= row * 128 + 128)
                {
                    words.add(static_cast<short>(i));
                }
            }
            words.add(DoomLineBlockGrid::LIST_END);
        }
    }
    return DoomLineBlockGrid(words);
}

DoomMap DoomSceneWalkerTest::hall(int eastFloor, int eastCeiling)
{
    java::ArrayList<Vector2Di> vertices;
    vertices.add(Vector2Di(0, 0));
    vertices.add(Vector2Di(512, 0));
    vertices.add(Vector2Di(1024, 0));
    vertices.add(Vector2Di(1024, 1024));
    vertices.add(Vector2Di(512, 1024));
    vertices.add(Vector2Di(0, 1024));
    java::ArrayList<DoomSector> sectors;
    sectors.add(DoomSector(0, 256, java::String("FLOOR"), java::String("CEIL"), 160, 0, 0));
    sectors.add(DoomSector(eastFloor, eastCeiling, java::String("FLOOR"), java::String("CEIL"), 160, 0, 0));
    java::ArrayList<DoomLineSide> sides;
    for (int sector = 0; sector < 2; sector++)
    {
        sides.add(DoomLineSide(Vector2Di(0, 0), java::String("-"), java::String("-"), java::String("WALL"), sector));
    }
    const int blocks = DoomLineFlagUtil::getMask(DoomLineFlag::BLOCKS);
    const int noSide = DoomLineSideIndexUtil::getIndex(DoomLineSideIndex::NO_SIDE);
    // The walls look inside, at their right
    java::ArrayList<DoomLine> lines;
    lines.add(DoomLine(1, 0, blocks, 0, 0, 0, noSide));
    lines.add(DoomLine(2, 1, blocks, 0, 0, 1, noSide));
    lines.add(DoomLine(3, 2, blocks, 0, 0, 1, noSide));
    lines.add(DoomLine(4, 3, blocks, 0, 0, 1, noSide));
    lines.add(DoomLine(5, 4, blocks, 0, 0, 0, noSide));
    lines.add(DoomLine(0, 5, blocks, 0, 0, 0, noSide));
    lines.add(DoomLine(1, 4, DoomLineFlagUtil::getMask(DoomLineFlag::TWO_SIDED), 0, 0, 1, 0));
    java::ArrayList<DoomBspLineSegment> segs;
    segs.add(DoomBspLineSegment(1, 4, 0x4000, 6, 0, 0));
    segs.add(DoomBspLineSegment(4, 1, -0x4000, 6, 1, 0));
    java::ArrayList<DoomBspLeaf> subSectors;
    subSectors.add(DoomBspLeaf(1, 0));
    subSectors.add(DoomBspLeaf(1, 1));
    java::ArrayList<DoomBspNode> nodes;
    nodes.add(DoomBspNode(Vector2Di(512, 0), Vector2Di(0, 1024), Bounds2Di(Vector2Di(512, 0), Vector2Di(1024, 1024)),
                          Bounds2Di(Vector2Di(0, 0), Vector2Di(512, 1024)), 0 | DoomBspNode::LEAF_FLAG,
                          1 | DoomBspNode::LEAF_FLAG));
    java::ArrayList<unsigned char> rejectBytes;
    return DoomMap(java::String("HALL"), DoomSkyBackground(java::String("F_SKY1"), java::String("SKY1")), vertices,
                   sectors, sides, lines, segs, subSectors, nodes, blockMapOf(vertices, lines, 9, 9),
                   DoomSectorReachRejectionTable(2, rejectBytes));
}

java::ArrayList<DoomMapThing> DoomSceneWalkerTest::playerAt(int x, int y, int angle)
{
    java::ArrayList<DoomMapThing> things;
    things.add(DoomMapThing(Vector2Di(x, y), angle,
                            DoomMapThingTypeUtil::getDoomEdNum(DoomMapThingType::PLAYER_1_START), 7));
    return things;
}

TEST_F(DoomSceneWalkerTest, StartsAtTheStartOfTheFirstPlayerWithItsEyes)
{
    // Arrange
    const DoomMap map = hall(16, 256);

    // Action
    const DoomSceneWalker west(map, playerAt(256, 512, 90));
    const DoomSceneWalker middle(map, java::ArrayList<DoomMapThing>());

    // Assert: without a start, the middle of the map facing east
    EXPECT_DOUBLE_EQ(256.0, west.getEyePosition().x());
    EXPECT_DOUBLE_EQ(512.0, west.getEyePosition().y());
    EXPECT_DOUBLE_EQ(41.0, west.getEyePosition().z());
    EXPECT_NEAR(std::acos(-1.0) / 2.0, west.getYaw(), 1e-9);
    EXPECT_DOUBLE_EQ(512.0, middle.getEyePosition().x());
    EXPECT_DOUBLE_EQ(512.0, middle.getEyePosition().y());
    EXPECT_DOUBLE_EQ(0.0, middle.getYaw());
    EXPECT_EQ(SceneWalker::WALKING, west.getStatus());
    EXPECT_EQ(35, west.getTicsPerSecond());
}

TEST_F(DoomSceneWalkerTest, WalksAsThePlayerOfTheEngineAndNeverStops)
{
    // Arrange: the motion of a player on the same map, at the same start
    const DoomMap map = hall(16, 256);
    const DoomMapDynamicState state(map);
    const DoomMapCollision collision(map, state, true);
    DoomPlayerMotion motion(collision, 256, 512, 0);
    DoomSceneWalker walker(map, playerAt(256, 512, 0));

    for (int i = 0; i < 140; i++)
    {
        // Action: run, step aside and turn, up the step into the east room and against its wall
        const WalkCommand command(i < 100 ? RUN : 0, i % 3 == 0 ? 0x18 : 0, i >= 20 && i < 30 ? 640 : 0);
        motion.tic(command);
        walker.tic(command);

        // Assert
        const Vector3Dd eye = walker.getEyePosition();
        ASSERT_DOUBLE_EQ(motion.getBody().getX() / 65536.0, eye.x()) << "tic " << i;
        ASSERT_DOUBLE_EQ(motion.getBody().getY() / 65536.0, eye.y()) << "tic " << i;
        ASSERT_DOUBLE_EQ(motion.getViewZ() / 65536.0, eye.z()) << "tic " << i;
        ASSERT_EQ(SceneWalker::WALKING, walker.getStatus()) << "tic " << i;
    }
    EXPECT_GT(walker.getEyePosition().x(), 512.0);
}

TEST_F(DoomSceneWalkerTest, GoesThroughTheWallsWithASectorBehindAndNotThroughTheOthers)
{
    // Arrange: east rooms closed as a door (the ceiling on the floor) and with a step of 64 units
    DoomSceneWalker closed(hall(0, 0), playerAt(256, 512, 0));
    DoomSceneWalker step(hall(64, 256), playerAt(256, 512, 0));

    // Action: run east for three seconds, against the east wall
    for (int i = 0; i < 105; i++)
    {
        closed.tic(WalkCommand(RUN, 0, 0));
        step.tic(WalkCommand(RUN, 0, 0));
    }

    // Action: stand until the momentum and the bob of the walk end
    for (int i = 0; i < 70; i++)
    {
        closed.tic(WalkCommand());
        step.tic(WalkCommand());
    }

    // Assert: in the east rooms, on their floors, stopped by the one sided east wall (the radius is 16 units)
    EXPECT_GT(closed.getEyePosition().x(), 900.0);
    EXPECT_LE(closed.getEyePosition().x(), 1024.0 - 16.0);
    EXPECT_EQ(0, closed.getMotion().getBody().getZ());
    EXPECT_GT(step.getEyePosition().x(), 900.0);
    EXPECT_LE(step.getEyePosition().x(), 1024.0 - 16.0);
    EXPECT_EQ(64 * FixedPointDefs::FRACUNIT, step.getMotion().getBody().getZ());
    EXPECT_DOUBLE_EQ(64.0 + 41.0, step.getEyePosition().z());
}
