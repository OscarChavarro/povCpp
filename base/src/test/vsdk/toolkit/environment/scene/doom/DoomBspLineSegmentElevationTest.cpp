#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/doom/DoomBspLeafTestFixtures.h"
#include "vsdk/toolkit/environment/scene/doom/DoomBspLineSegmentElevation.h"
#include "vsdk/toolkit/environment/scene/doom/DoomMapSurfacesTestRooms.h"

/**
The tests of DoomBspLineSegmentElevation, with the line segments of DoomBspLeafTestFixtures::splitLines, whose top
line (0) the node cuts at its middle, and with the two sides of the line of DoomMapSurfacesTest::rooms.
*/
class DoomBspLineSegmentElevationTest : public ::testing::Test, protected DoomMapSurfacesTestRooms
{
  protected:
    DoomMapMedia *images;

    DoomBspLineSegmentElevationTest();
    ~DoomBspLineSegmentElevationTest() override;
};

DoomBspLineSegmentElevationTest::DoomBspLineSegmentElevationTest()
    : images(media())
{
}

DoomBspLineSegmentElevationTest::~DoomBspLineSegmentElevationTest()
{
    delete images;
}

TEST_F(DoomBspLineSegmentElevationTest, TheSpanOfALineSegmentIsItsPartOfTheWallOfItsSide)
{
    // Arrange
    const DoomMap map = DoomBspLeafTestFixtures::splitLines();

    // Action
    const DoomBspLineSegmentElevation right(map, *images, 0);
    const DoomBspLineSegmentElevation left(map, *images, 5);

    // Assert: the wall of the whole side, the half of each seg, and the cut of the node between them
    EXPECT_EQ(0, right.getLineSegment());
    EXPECT_EQ(64, right.getOffset());
    EXPECT_EQ(0, right.getSide().getLineSide());
    EXPECT_DOUBLE_EQ(128.0, right.getSide().getLength());
    EXPECT_DOUBLE_EQ(64.0, right.getSpanStart());
    EXPECT_DOUBLE_EQ(128.0, right.getSpanEnd());
    EXPECT_DOUBLE_EQ(64.0, right.getSpanLength());
    ASSERT_EQ(1, right.getCuts().size());
    EXPECT_DOUBLE_EQ(64.0, right.getCuts().get(0));
    EXPECT_DOUBLE_EQ(0.0, left.getSpanStart());
    EXPECT_DOUBLE_EQ(64.0, left.getSpanEnd());
    EXPECT_EQ(0, left.getOffset());
}

TEST_F(DoomBspLineSegmentElevationTest, ALineSegmentOfTheBackSideStartsAtTheEndOfItsLine)
{
    // Action
    const DoomBspLineSegmentElevation back(rooms(0, "-", 0, false), *images, 1);

    // Assert: the whole side, without cuts, as high as the room of the back side
    EXPECT_EQ(1, back.getSide().getLineSide());
    EXPECT_DOUBLE_EQ(0.0, back.getSpanStart());
    EXPECT_DOUBLE_EQ(128.0, back.getSpanEnd());
    EXPECT_DOUBLE_EQ(80.0, back.getSide().getHeight());
    EXPECT_EQ(0, back.getCuts().size());
}
