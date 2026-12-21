#include <gtest/gtest.h>

#include "vsdk/toolkit/environment/geometry/doom/DoomBspPartitionLine.h"

/**
Partition lines clipped to the window from (0, 0) to (128, 64).

C++ counterpart of Java's `DoomBspPartitionLineTest`.
*/
namespace {

const double EPS = 1.0e-9;

Bounds2Di window()
{
    return Bounds2Di(Vector2Di(0, 0), Vector2Di(128, 64));
}

DoomBspNode node(int x, int y, int dx, int dy)
{
    return DoomBspNode(Vector2Di(x, y), Vector2Di(dx, dy), Bounds2Di(), Bounds2Di(), 0, 0);
}

void expectPoint(const Vector2Dd &point, double expectedX, double expectedY)
{
    EXPECT_NEAR(point.x, expectedX, EPS);
    EXPECT_NEAR(point.y, expectedY, EPS);
}

}

TEST(DoomBspPartitionLineTest, VerticalLineCrossesTheWindow)
{
    // Action
    DoomBspPartitionLine *line = DoomBspPartitionLine::clip(node(32, 16, 0, -8), window());

    // Assert: from the top to the bottom, as the direction goes
    ASSERT_NE(line, nullptr);
    expectPoint(line->getStart(), 32.0, 64.0);
    expectPoint(line->getEnd(), 32.0, 0.0);
    delete line;
}

TEST(DoomBspPartitionLineTest, DiagonalLineFromOutsideTheWindow)
{
    // Action: the line y = x, through (-100, -100) with direction (16, 16)
    DoomBspPartitionLine *line = DoomBspPartitionLine::clip(node(-100, -100, 16, 16), window());

    // Assert
    ASSERT_NE(line, nullptr);
    expectPoint(line->getStart(), 0.0, 0.0);
    expectPoint(line->getEnd(), 64.0, 64.0);
    delete line;
}

TEST(DoomBspPartitionLineTest, LineThatMissesTheWindowOrHasNoDirection)
{
    // Assert
    EXPECT_EQ(DoomBspPartitionLine::clip(node(0, 100, 1, 0), window()), nullptr);
    EXPECT_EQ(DoomBspPartitionLine::clip(node(10, 10, 0, 0), window()), nullptr);
}
