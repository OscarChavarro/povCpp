#include <gtest/gtest.h>

#include "vsdk/toolkit/gui/TextVisualConfiguration.h"

/**
C++ port of
`java/base/src/test/vsdk/toolkit/gui/TextVisualConfigurationTest.java`.
The visual characteristics of text: font, colors, border and the images of
the characters already drawn.

C++ port note: an empty font name stands for Java's null one, and the colors
are values, so they are compared instead of checked for identity.
*/

TEST(TextVisualConfigurationTest, given_newConfiguration_when_created_then_isWhiteOnBlackWithoutFont)
{
    // Action
    TextVisualConfiguration configuration;

    // Assert
    EXPECT_TRUE(configuration.getFontName().isEmpty());
    EXPECT_EQ(configuration.getFontSize(), 16);
    EXPECT_EQ(configuration.getBorderSize(), 1);
    EXPECT_EQ(configuration.getForegroundColor().getR(), 1.0);
    EXPECT_EQ(configuration.getForegroundColor().getG(), 1.0);
    EXPECT_EQ(configuration.getForegroundColor().getB(), 1.0);
    EXPECT_EQ(configuration.getBackgroundColor().getR(), 0.0);
    EXPECT_EQ(configuration.getBackgroundColor().getG(), 0.0);
    EXPECT_EQ(configuration.getBackgroundColor().getB(), 0.0);
    EXPECT_TRUE(configuration.getCharacterSprites().isEmpty());
}

TEST(TextVisualConfigurationTest, given_changedConfiguration_when_readingIt_then_givesTheNewValues)
{
    // 1. Arrange
    TextVisualConfiguration configuration;
    ColorRgb red(1, 0, 0);
    ColorRgb blue(0, 0, 1);
    RGBAImageUncompressed sprite;

    // Action
    configuration.setFontName("Courier");
    configuration.setFontSize(24);
    configuration.setBorderSize(3);
    configuration.setForegroundColor(red);
    configuration.setBackgroundColor(blue);
    configuration.getCharacterSprites().put("A", &sprite);

    // Assert
    EXPECT_STREQ(configuration.getFontName().c_str(), "Courier");
    EXPECT_EQ(configuration.getFontSize(), 24);
    EXPECT_EQ(configuration.getBorderSize(), 3);
    EXPECT_EQ(configuration.getForegroundColor().getR(), 1.0);
    EXPECT_EQ(configuration.getForegroundColor().getB(), 0.0);
    EXPECT_EQ(configuration.getBackgroundColor().getB(), 1.0);
    EXPECT_EQ(configuration.getBackgroundColor().getR(), 0.0);
    ASSERT_NE(configuration.getCharacterSprites().get("A"), nullptr);
    EXPECT_EQ(*configuration.getCharacterSprites().get("A"), &sprite);
    EXPECT_EQ(configuration.getCharacterSprites().size(), 1);
}
