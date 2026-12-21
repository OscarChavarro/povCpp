#include <cmath>
#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/numericalAnalysis/fixedPointArithmetic/FixedPoint.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMap.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapDynamicState.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapThing.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomPlanarGeometry.h"
#include "vsdk/toolkit/environment/scene/WalkCommand.h"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/geometry/doom/wad/WadArchivePersistence.h"
#include "vsdk/toolkit/io/geometry/doom/DoomMapPersistence.h"
#include "vsdk/toolkit/numericalAnalysis/lookUpTables/LookUpTableTrigonometric.h"
#include "vsdk/toolkit/physics/doom/DoomMapCollision.h"
#include "vsdk/toolkit/physics/doom/DoomPlayerMotion.h"
#include "vsdk/toolkit/io/geometry/doom/wad/DoomTestWads.h"

/**
The tests of DoomPlayerMotion, with their helpers.
*/
class DoomPlayerMotionTest : public ::testing::Test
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

    static double units(fixed_t value);

    /**
    Moves the player the given tics with the same command
    */
    static void walk(DoomPlayerMotion &player, int tics, const WalkCommand &command);

    /**
    The player of the first map of a WAD file of the tests runs, steps aside and turns for a minute from its start, and
    never goes through a one sided wall nor under the floor; through the two sided walls or stopped by them
    */
    static void expectThePlayerNeverGoesThroughAWall(const char *fileName, bool throughTwoSidedWalls);
};

DoomLineBlockGrid DoomPlayerMotionTest::blockMapOf(const java::ArrayList<Vector2Di> &vertices,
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

DoomMap DoomPlayerMotionTest::hall(int eastFloor, int eastCeiling)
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

double DoomPlayerMotionTest::units(fixed_t value)
{
    return value / 65536.0;
}

void DoomPlayerMotionTest::walk(DoomPlayerMotion &player, int tics, const WalkCommand &command)
{
    for (int i = 0; i < tics; i++)
    {
        player.tic(command);
    }
}

TEST_F(DoomPlayerMotionTest, StartsOnTheFloorOfItsSectorWithTheViewAtItsEyes)
{
    // Arrange
    const DoomMap collisionMap = hall(16, 256);
    const DoomMapDynamicState collisionState(collisionMap);
    const DoomMapCollision collision(collisionMap, collisionState);

    // Action
    const DoomPlayerMotion west(collision, 256, 512, 0);
    const DoomPlayerMotion east(collision, 768, 512, 100);

    // Assert
    EXPECT_EQ(0, collision.sectorAt(256 << FixedPointDefs::FRACBITS, 512 << FixedPointDefs::FRACBITS));
    EXPECT_EQ(1, collision.sectorAt(768 << FixedPointDefs::FRACBITS, 512 << FixedPointDefs::FRACBITS));
    EXPECT_EQ(0, west.getBody().getZ());
    EXPECT_EQ(41 * FixedPointDefs::FRACUNIT, west.getViewZ());
    EXPECT_EQ(16 * FixedPointDefs::FRACUNIT, east.getBody().getZ());
    EXPECT_EQ(57 * FixedPointDefs::FRACUNIT, east.getViewZ());
    // The angles of the things go in steps of 45 degrees
    EXPECT_EQ(static_cast<angle_t>(LookUpTableTrigonometricDefs::ANG90), east.getBody().getAngle());
}

TEST_F(DoomPlayerMotionTest, RunsAndWalksAtTheSpeedsOfTheEngine)
{
    // Arrange
    const DoomMap collisionMap = hall(0, 256);
    const DoomMapDynamicState collisionState(collisionMap);
    const DoomMapCollision collision(collisionMap, collisionState);
    DoomPlayerMotion runner(collision, 32, 512, 0);
    DoomPlayerMotion walker(collision, 32, 512, 0);

    // Action
    walk(runner, 1, WalkCommand(RUN, 0, 0));
    const fixed_t firstStep = runner.getBody().getX() - (32 << FixedPointDefs::FRACBITS);
    walk(runner, 24, WalkCommand(RUN, 0, 0));
    const fixed_t before = runner.getBody().getX();
    walk(runner, 1, WalkCommand(RUN, 0, 0));
    walk(walker, 40, WalkCommand(WALK, 0, 0));
    const fixed_t walkerBefore = walker.getBody().getX();
    walk(walker, 1, WalkCommand(WALK, 0, 0));

    // Assert: the first tic moves a thrust of 0x32 * 2048, and each tic
    // thrusts again and keeps 0xe800 / 0x10000 of the speed: the step of the
    // tic n is thrust (1 - f^n) / (1 - f), which tends to 16.67 units running
    // and to 8.33 walking.  The sine of the angle 0 is not 0: the player goes
    // a bit to the north
    EXPECT_EQ(FixedPoint::fixedMul(RUN * 2048, LookUpTableTrigonometric::getFinecosine()[0]), firstStep);
    const double friction = 0xe800 / 65536.0;
    EXPECT_NEAR(1.5625 * (1 - std::pow(friction, 26)) / (1 - friction), units(runner.getBody().getX() - before),
                0.05);
    EXPECT_NEAR(0.78125 * (1 - std::pow(friction, 41)) / (1 - friction),
                units(walker.getBody().getX() - walkerBefore), 0.05);
    EXPECT_NEAR(512.0, units(runner.getBody().getY()), 0.2);
}

TEST_F(DoomPlayerMotionTest, FrictionStopsThePlayerWithoutCommands)
{
    // Arrange
    const DoomMap collisionMap = hall(0, 256);
    const DoomMapDynamicState collisionState(collisionMap);
    const DoomMapCollision collision(collisionMap, collisionState);
    DoomPlayerMotion player(collision, 32, 512, 0);
    walk(player, 10, WalkCommand(RUN, 0, 0));

    // Action
    walk(player, 70, WalkCommand(0, 0, 0));

    // Assert
    EXPECT_EQ(0, player.getBody().getMomentumX());
    EXPECT_EQ(0, player.getBody().getMomentumY());
    EXPECT_EQ(41 * FixedPointDefs::FRACUNIT, player.getViewZ());
}

TEST_F(DoomPlayerMotionTest, TurnsWithTheCommands)
{
    // Arrange
    const DoomMap collisionMap = hall(0, 256);
    const DoomMapDynamicState collisionState(collisionMap);
    const DoomMapCollision collision(collisionMap, collisionState);
    DoomPlayerMotion player(collision, 256, 512, 0);

    // Action: 1280 per tic is 7.03 degrees, and 64 tics a quarter of a turn
    walk(player, 64, WalkCommand(0, 0, 1280));

    // Assert
    EXPECT_EQ(static_cast<angle_t>(LookUpTableTrigonometricDefs::ANG90), player.getBody().getAngle());
    EXPECT_EQ(256 * FixedPointDefs::FRACUNIT, player.getBody().getX());
}

TEST_F(DoomPlayerMotionTest, AWallStopsThePlayerAtItsRadius)
{
    // Arrange
    const DoomMap collisionMap = hall(0, 256);
    const DoomMapDynamicState collisionState(collisionMap);
    const DoomMapCollision collision(collisionMap, collisionState);
    DoomPlayerMotion player(collision, 256, 512, 180);

    // Action
    walk(player, 105, WalkCommand(RUN, 0, 0));

    // Assert
    EXPECT_GE(player.getBody().getX(), 16 * FixedPointDefs::FRACUNIT);
    EXPECT_LT(player.getBody().getX(), 18 * FixedPointDefs::FRACUNIT);
    EXPECT_TRUE(collision.checkPosition(player.getBody().getX(), player.getBody().getY(), DoomPlayerMotion::RADIUS)
                    .isFree());
}

TEST_F(DoomPlayerMotionTest, SlidesAlongAWallThatItRunsInto)
{
    // Arrange: north west, towards the west wall
    const DoomMap collisionMap = hall(0, 256);
    const DoomMapDynamicState collisionState(collisionMap);
    const DoomMapCollision collision(collisionMap, collisionState);
    DoomPlayerMotion player(collision, 128, 256, 135);

    // Action
    walk(player, 35, WalkCommand(RUN, 0, 0));

    // Assert: stopped by the wall, it went on to the north
    EXPECT_LT(player.getBody().getX(), 18 * FixedPointDefs::FRACUNIT);
    EXPECT_GE(player.getBody().getX(), 16 * FixedPointDefs::FRACUNIT);
    EXPECT_GT(player.getBody().getY(), 450 * FixedPointDefs::FRACUNIT);
}

TEST_F(DoomPlayerMotionTest, ClimbsAStepOf24UnitsWithASmoothRiseOfTheView)
{
    // Arrange
    const DoomMap collisionMap = hall(24, 256);
    const DoomMapDynamicState collisionState(collisionMap);
    const DoomMapCollision collision(collisionMap, collisionState);
    DoomPlayerMotion player(collision, 448, 512, 0);
    fixed_t lowestViewHeight = DoomPlayerMotion::VIEW_HEIGHT;
    int climbedAt = -1;

    // Action
    for (int tic = 0; tic < 40; tic++)
    {
        player.tic(WalkCommand(WALK, 0, 0));
        if (climbedAt < 0 && player.getBody().getZ() == 24 * FixedPointDefs::FRACUNIT)
        {
            climbedAt = tic;
        }
        if (player.getViewHeight() < lowestViewHeight)
        {
            lowestViewHeight = player.getViewHeight();
        }
    }
    walk(player, 70, WalkCommand(0, 0, 0));

    // Assert: the body went up at once, the eyes went down 24 units with it
    // and then rose back to their height
    EXPECT_GE(climbedAt, 0);
    EXPECT_GT(units(player.getBody().getX()), 512.0);
    EXPECT_EQ(24 * FixedPointDefs::FRACUNIT, player.getBody().getZ());
    EXPECT_NEAR(41.0 - 24.0, units(lowestViewHeight), 1.0);
    EXPECT_EQ(DoomPlayerMotion::VIEW_HEIGHT, player.getViewHeight());
    EXPECT_EQ(65 * FixedPointDefs::FRACUNIT, player.getViewZ());
}

TEST_F(DoomPlayerMotionTest, AHigherStepOrALowOpeningStopsThePlayer)
{
    // Arrange
    const DoomMap stepMap = hall(25, 256);
    const DoomMapDynamicState stepState(stepMap);
    const DoomMapCollision step(stepMap, stepState);
    const DoomMap openingMap = hall(0, 55);
    const DoomMapDynamicState openingState(openingMap);
    const DoomMapCollision opening(openingMap, openingState);
    DoomPlayerMotion climber(step, 448, 512, 0);
    DoomPlayerMotion crawler(opening, 448, 512, 0);

    // Action
    walk(climber, 35, WalkCommand(RUN, 0, 0));
    walk(crawler, 35, WalkCommand(RUN, 0, 0));

    // Assert: they stop before the box of the body crosses the line x = 512
    EXPECT_LE(climber.getBody().getX() + DoomPlayerMotion::RADIUS, 512 * FixedPointDefs::FRACUNIT);
    EXPECT_GT(climber.getBody().getX() + DoomPlayerMotion::RADIUS, 510 * FixedPointDefs::FRACUNIT);
    EXPECT_LE(crawler.getBody().getX() + DoomPlayerMotion::RADIUS, 512 * FixedPointDefs::FRACUNIT);
    EXPECT_EQ(0, climber.getBody().getZ());
}

TEST_F(DoomPlayerMotionTest, FallsDownWithGravityAndSquatsOnAHardLanding)
{
    // Arrange: from the east room, 64 units over the west one
    const DoomMap collisionMap = hall(64, 256);
    const DoomMapDynamicState collisionState(collisionMap);
    const DoomMapCollision collision(collisionMap, collisionState);
    DoomPlayerMotion player(collision, 560, 512, 180);
    int ticsInTheAir = 0;
    fixed_t lowestViewHeight = DoomPlayerMotion::VIEW_HEIGHT;

    // Action
    for (int tic = 0; tic < 70; tic++)
    {
        player.tic(WalkCommand(tic < 10 ? RUN : 0, 0, 0));
        if (player.getBody().getZ() > player.getBody().getFloorZ())
        {
            ticsInTheAir++;
        }
        if (player.getViewHeight() < lowestViewHeight)
        {
            lowestViewHeight = player.getViewHeight();
        }
    }

    // Assert: 64 units take 10 tics of gravity, and the view goes down
    EXPECT_EQ(0, player.getBody().getZ());
    EXPECT_EQ(0, player.getBody().getFloorZ());
    EXPECT_GE(ticsInTheAir, 9);
    EXPECT_LE(ticsInTheAir, 11);
    EXPECT_LT(lowestViewHeight, 40 * FixedPointDefs::FRACUNIT);
    EXPECT_EQ(DoomPlayerMotion::VIEW_HEIGHT, player.getViewHeight());
}

TEST_F(DoomPlayerMotionTest, TheViewBobsWhileThePlayerWalks)
{
    // Arrange
    const DoomMap collisionMap = hall(0, 256);
    const DoomMapDynamicState collisionState(collisionMap);
    const DoomMapCollision collision(collisionMap, collisionState);
    DoomPlayerMotion player(collision, 32, 512, 0);
    fixed_t lowest = 1000 * FixedPointDefs::FRACUNIT;
    fixed_t highest = -1000 * FixedPointDefs::FRACUNIT;

    // Action
    for (int tic = 0; tic < 40; tic++)
    {
        player.tic(WalkCommand(RUN, 0, 0));
        if (tic >= 10)
        {
            lowest = player.getViewZ() < lowest ? player.getViewZ() : lowest;
            highest = player.getViewZ() > highest ? player.getViewZ() : highest;
        }
    }

    // Assert: running, the bob is at its top, 16 units, and the eyes go 8
    // units up and down
    EXPECT_EQ(DoomPlayerMotion::MAXIMUM_BOB, player.getBob());
    EXPECT_NEAR(49.0, units(highest), 0.1);
    EXPECT_NEAR(33.0, units(lowest), 0.1);
}

void DoomPlayerMotionTest::expectThePlayerNeverGoesThroughAWall(const char *fileName, bool throughTwoSidedWalls)
{
    // Arrange
    const java::String path = DoomTestWads::pathOf(fileName);
    FilePersistenceElement *in = FilePersistenceElement::open(path.c_str(), FilePersistenceElement::OPEN_READ);
    if (in == nullptr)
    {
        GTEST_SKIP() << DoomTestWads::notFound(fileName).c_str();
    }
    const WadDirectory directory = WadArchivePersistence::importDirectory(*in);
    const int marker = DoomMapPersistence::findMaps(directory).get(0);
    const DoomMap map = DoomMapPersistence::importMap(*in, directory, marker,
                                                      DoomSkyBackground(java::String("F_SKY1"), java::String("SKY1")));
    const java::ArrayList<DoomMapThing> things = DoomMapPersistence::importMapThings(*in, directory, marker);
    in->close();
    delete in;
    const DoomMapDynamicState state(map);
    const DoomMapCollision collision(map, state, throughTwoSidedWalls);
    int startX;
    int startY;
    int startAngle;
    DoomPlayerMotion::startOf(map, things, startX, startY, startAngle);
    DoomPlayerMotion player(collision, startX, startY, startAngle);
    long int moves = 0;
    int crossedWalls = 0;
    int belowTheFloor = 0;

    // Action: runs, steps aside and turns for a minute
    for (int tic = 0; tic < 35 * 60; tic++)
    {
        const fixed_t x = player.getBody().getX();
        const fixed_t y = player.getBody().getY();
        player.tic(WalkCommand(RUN, (tic / 50) % 3 == 0 ? 0x28 : 0, (tic / 35) % 4 == 0 ? 300 : 0));
        const DoomDirectedLine move(x, y, player.getBody().getX() - x, player.getBody().getY() - y);
        moves += (move.getDirectionX() != 0 || move.getDirectionY() != 0) ? 1 : 0;
        for (long int i = 0; i < collision.getWallCount(); i++)
        {
            const DoomWall &wall = collision.getWall(i);
            const DoomDirectedLine &line = wall.getLine();
            if (wall.getBackSector() != DoomWall::NO_SECTOR || (move.getDirectionX() == 0 && move.getDirectionY() == 0))
            {
                continue;
            }
            const int from = DoomPlanarGeometry::pointOnDivlineSide(x, y, &line);
            const int to =
                DoomPlanarGeometry::pointOnDivlineSide(x + move.getDirectionX(), y + move.getDirectionY(), &line);
            const int start = DoomPlanarGeometry::pointOnDivlineSide(line.getX(), line.getY(), &move);
            const int end = DoomPlanarGeometry::pointOnDivlineSide(line.getX() + line.getDirectionX(),
                                                                   line.getY() + line.getDirectionY(), &move);
            crossedWalls += (from != to && start != end) ? 1 : 0;
        }
        belowTheFloor += player.getBody().getZ() < player.getBody().getFloorZ() ? 1 : 0;
    }

    // Assert
    EXPECT_EQ(0, crossedWalls);
    EXPECT_EQ(0, belowTheFloor);
    EXPECT_GT(moves, 35 * 10);
}
TEST_F(DoomPlayerMotionTest, ThePlayerOfE1M1OfTheDoomWadNeverGoesThroughAWall)
{
    expectThePlayerNeverGoesThroughAWall("doom.wad", false);
}

TEST_F(DoomPlayerMotionTest, ThePlayerOfE1M1OfTheSharewareWadNeverGoesThroughAWall)
{
    expectThePlayerNeverGoesThroughAWall("doomShareware.wad", false);
}

TEST_F(DoomPlayerMotionTest, ThroughTheTwoSidedWallsThePlayerOfE1M1NeverGoesThroughAOneSidedWall)
{
    expectThePlayerNeverGoesThroughAWall("doom.wad", true);
}
