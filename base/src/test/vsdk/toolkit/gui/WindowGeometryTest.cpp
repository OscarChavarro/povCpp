#include <gtest/gtest.h>

#include "vsdk/toolkit/gui/WindowGeometry.h"

namespace {

WindowGeometry
parsed(const char *text) {
    WindowGeometry geometry;
    EXPECT_TRUE(WindowGeometry::parse(java::String(text), &geometry)) << text;
    return geometry;
}

}

TEST(WindowGeometryTest, FullGeometry) {
    // Act
    const WindowGeometry geometry = parsed("400x300+50+60");

    // Assert
    EXPECT_TRUE(geometry.isWidthGiven());
    EXPECT_TRUE(geometry.isHeightGiven());
    EXPECT_TRUE(geometry.isXGiven());
    EXPECT_TRUE(geometry.isYGiven());
    EXPECT_FALSE(geometry.isXNegative());
    EXPECT_EQ(geometry.getWidth(), 400);
    EXPECT_EQ(geometry.getHeight(), 300);
    EXPECT_EQ(geometry.getX(), 50);
    EXPECT_EQ(geometry.getY(), 60);
    EXPECT_STREQ(geometry.toString().c_str(), "400x300+50+60");
}

TEST(WindowGeometryTest, PartsMayBeMissing) {
    // XParseGeometry cases: size only, place only, width only, height only
    const WindowGeometry size = parsed("=800X600");
    const WindowGeometry place = parsed("+0+0");
    const WindowGeometry width = parsed("640");
    const WindowGeometry height = parsed("x480");
    const WindowGeometry xOnly = parsed("-10");

    EXPECT_TRUE(size.isWidthGiven() && size.isHeightGiven());
    EXPECT_FALSE(size.isPositionGiven());
    EXPECT_STREQ(size.toString().c_str(), "800x600");
    EXPECT_FALSE(place.isWidthGiven());
    EXPECT_TRUE(place.isXGiven() && place.isYGiven());
    EXPECT_TRUE(width.isWidthGiven());
    EXPECT_FALSE(width.isHeightGiven());
    EXPECT_FALSE(height.isWidthGiven());
    EXPECT_EQ(height.getHeight(), 480);
    EXPECT_TRUE(xOnly.isXGiven());
    EXPECT_FALSE(xOnly.isYGiven());
    EXPECT_TRUE(xOnly.isXNegative());
}

TEST(WindowGeometryTest, NegativeOffsetsCountFromTheOtherEdge) {
    // Arrange
    const WindowGeometry geometry = parsed("200x100-0-20");

    // Act and assert: a 1000x800 screen
    EXPECT_TRUE(geometry.isXNegative());
    EXPECT_TRUE(geometry.isYNegative());
    EXPECT_EQ(geometry.resolveX(1000, 200, 7), 800);
    EXPECT_EQ(geometry.resolveY(800, 100, 7), 680);
    EXPECT_STREQ(geometry.toString().c_str(), "200x100-0-20");
}

TEST(WindowGeometryTest, DefaultsForTheMissingParts) {
    // Arrange
    const WindowGeometry geometry = parsed("x480");

    // Assert
    EXPECT_EQ(geometry.resolveWidth(640), 640);
    EXPECT_EQ(geometry.resolveHeight(600), 480);
    EXPECT_EQ(geometry.resolveX(1000, 640, 12), 12);
}

TEST(WindowGeometryTest, MalformedTextsAreRejected) {
    WindowGeometry geometry(1, 2);
    const char *wrong[] = {"", "=", "abc", "400x", "400y300", "400x300+", "400x300+10+", "+10+20+30", "400x300 ",
        "x", "-"};
    for ( int i = 0; i < 11; i++ ) {
        EXPECT_FALSE(WindowGeometry::parse(java::String(wrong[i]), &geometry)) << wrong[i];
    }
    // The geometry is left as it was
    EXPECT_STREQ(geometry.toString().c_str(), "1x2");
}
