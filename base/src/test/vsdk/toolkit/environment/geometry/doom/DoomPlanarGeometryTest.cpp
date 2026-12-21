#include <gtest/gtest.h>

#include "vsdk/toolkit/environment/geometry/doom/DoomPlanarGeometry.h"

TEST(DoomPlanarGeometryTest, PointToAngleGivesTheAnglesOfTheAxesAndTheDiagonals)
{
    EXPECT_EQ(0u, DoomPlanarGeometry::pointToAngle(0, 0, FixedPointDefs::FRACUNIT, 0));
    EXPECT_EQ(static_cast<angle_t>(LookUpTableTrigonometricDefs::ANG90 - 1), DoomPlanarGeometry::pointToAngle(0, 0, 0, FixedPointDefs::FRACUNIT));
    EXPECT_EQ(static_cast<angle_t>(LookUpTableTrigonometricDefs::ANG180), DoomPlanarGeometry::pointToAngle(0, 0, -FixedPointDefs::FRACUNIT, 0) + 1);
    EXPECT_NEAR(static_cast<double>(LookUpTableTrigonometricDefs::ANG45), DoomPlanarGeometry::pointToAngle(0, 0, FixedPointDefs::FRACUNIT, FixedPointDefs::FRACUNIT), 1 << 20);
    // The same point
    EXPECT_EQ(0u, DoomPlanarGeometry::pointToAngle(FixedPointDefs::FRACUNIT, FixedPointDefs::FRACUNIT, FixedPointDefs::FRACUNIT, FixedPointDefs::FRACUNIT));
}

TEST(DoomPlanarGeometryTest, AproxDistanceAddsHalfTheShorterSide)
{
    EXPECT_EQ(6 * FixedPointDefs::FRACUNIT, DoomPlanarGeometry::aproxDistance(3 * FixedPointDefs::FRACUNIT, -4 * FixedPointDefs::FRACUNIT) + FixedPointDefs::FRACUNIT / 2);
    EXPECT_EQ(10 * FixedPointDefs::FRACUNIT, DoomPlanarGeometry::aproxDistance(-10 * FixedPointDefs::FRACUNIT, 0));
}

TEST(DoomPlanarGeometryTest, ClassifiesLinesAndBoxes)
{
    // Arrange: the line from (0, 0) to (0, 64), whose front is the east
    const fixed_t dy = 64 * FixedPointDefs::FRACUNIT;
    const Bounds2Di east(Vector2Di(8 * FixedPointDefs::FRACUNIT, 0), Vector2Di(24 * FixedPointDefs::FRACUNIT, 16 * FixedPointDefs::FRACUNIT));
    const Bounds2Di west(Vector2Di(-24 * FixedPointDefs::FRACUNIT, 0), Vector2Di(-8 * FixedPointDefs::FRACUNIT, 16 * FixedPointDefs::FRACUNIT));
    const Bounds2Di across(Vector2Di(-8 * FixedPointDefs::FRACUNIT, 0), Vector2Di(8 * FixedPointDefs::FRACUNIT, 16 * FixedPointDefs::FRACUNIT));

    // Action
    const int slope = DoomPlanarGeometry::slopeOf(0, dy);

    // Assert
    EXPECT_EQ(DoomPlanarGeometry::VERTICAL, slope);
    EXPECT_EQ(DoomPlanarGeometry::HORIZONTAL, DoomPlanarGeometry::slopeOf(dy, 0));
    EXPECT_EQ(DoomPlanarGeometry::POSITIVE, DoomPlanarGeometry::slopeOf(dy, dy));
    EXPECT_EQ(DoomPlanarGeometry::NEGATIVE, DoomPlanarGeometry::slopeOf(dy, -dy));
    EXPECT_EQ(0, DoomPlanarGeometry::boxOnLineSide(east, 0, 0, 0, dy, slope));
    EXPECT_EQ(1, DoomPlanarGeometry::boxOnLineSide(west, 0, 0, 0, dy, slope));
    EXPECT_EQ(-1, DoomPlanarGeometry::boxOnLineSide(across, 0, 0, 0, dy, slope));
    EXPECT_EQ(0, DoomPlanarGeometry::pointOnLineSide(FixedPointDefs::FRACUNIT, FixedPointDefs::FRACUNIT, 0, 0, 0, dy));
    EXPECT_EQ(1, DoomPlanarGeometry::pointOnSide(-FixedPointDefs::FRACUNIT, FixedPointDefs::FRACUNIT, 0, 0, 0, dy));
}

TEST(DoomPlanarGeometryTest, InterceptVectorIsTheFractionOfTheFirstLine)
{
    // Arrange: a trace from (0, 0) to (10, 0) and the line x = 5
    const DoomDirectedLine trace(0, 0, 10 * FixedPointDefs::FRACUNIT, 0);
    const DoomDirectedLine wall(5 * FixedPointDefs::FRACUNIT, -FixedPointDefs::FRACUNIT, 0, 2 * FixedPointDefs::FRACUNIT);

    // Action
    const fixed_t fraction = DoomPlanarGeometry::interceptVector(&trace, &wall);

    // Assert
    EXPECT_EQ(FixedPointDefs::FRACUNIT / 2, fraction);
    EXPECT_EQ(0, DoomPlanarGeometry::pointOnDivlineSide(FixedPointDefs::FRACUNIT, -FixedPointDefs::FRACUNIT, &trace));
    EXPECT_EQ(1, DoomPlanarGeometry::pointOnDivlineSide(FixedPointDefs::FRACUNIT, FixedPointDefs::FRACUNIT, &trace));
}
