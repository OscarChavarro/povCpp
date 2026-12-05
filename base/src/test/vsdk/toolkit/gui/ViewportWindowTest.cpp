#include <gtest/gtest.h>

#include "vsdk/toolkit/gui/ViewportWindow.h"

/**
C++ port of `java/base/src/test/vsdk/toolkit/gui/ViewportWindowTest.java`.
A viewport window: a rectangle of a canvas given in fractions of it, with a
border, a selected mark and an active mark.
*/

TEST(ViewportWindowTest, given_newWindow_when_created_then_coversTheCanvasSelectedAndActive)
{
    // Action
    ViewportWindow window;

    // Assert
    EXPECT_EQ(window.getViewportStartXPercent(), 0.0);
    EXPECT_EQ(window.getViewportStartYPercent(), 0.0);
    EXPECT_EQ(window.getViewportSizeXPercent(), 1.0);
    EXPECT_EQ(window.getViewportSizeYPercent(), 1.0);
    EXPECT_EQ(window.getBorder(), 2);
    EXPECT_TRUE(window.getSelected());
    EXPECT_TRUE(window.isActive());
}

TEST(ViewportWindowTest, given_changedWindow_when_readingIt_then_givesTheNewValues)
{
    // 1. Arrange
    ViewportWindow window;

    // Action
    window.setViewportStartXPercent(0.25);
    window.setViewportStartYPercent(0.5);
    window.setViewportSizeXPercent(0.5);
    window.setViewportSizeYPercent(0.25);
    window.setBorder(0);
    window.setSelected(false);
    window.setActive(false);

    // Assert
    EXPECT_EQ(window.getViewportStartXPercent(), 0.25);
    EXPECT_EQ(window.getViewportStartYPercent(), 0.5);
    EXPECT_EQ(window.getViewportSizeXPercent(), 0.5);
    EXPECT_EQ(window.getViewportSizeYPercent(), 0.25);
    EXPECT_EQ(window.getBorder(), 0);
    EXPECT_FALSE(window.getSelected());
    EXPECT_FALSE(window.isActive());
}

TEST(ViewportWindowTest, given_window_when_testingPoints_then_itsBordersAreInside)
{
    // 1. Arrange
    ViewportWindow window;
    window.setViewportStartXPercent(0.5);
    window.setViewportStartYPercent(0.25);
    window.setViewportSizeXPercent(0.5);
    window.setViewportSizeYPercent(0.5);

    // Action
    bool center = window.inside(0.75, 0.5);
    bool lowerLeftCorner = window.inside(0.5, 0.25);
    bool upperRightCorner = window.inside(1.0, 0.75);
    bool left = window.inside(0.49, 0.5);
    bool above = window.inside(0.75, 0.76);

    // Assert
    EXPECT_TRUE(center);
    EXPECT_TRUE(lowerLeftCorner);
    EXPECT_TRUE(upperRightCorner);
    EXPECT_FALSE(left);
    EXPECT_FALSE(above);
}
