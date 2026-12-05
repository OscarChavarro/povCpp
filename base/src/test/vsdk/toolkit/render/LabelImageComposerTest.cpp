#include <cstring>
#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/media/RGBAImageUncompressed.h"
#include "vsdk/toolkit/render/LabelImageComposer.h"

/**
C++ port of `java/base/src/test/vsdk/toolkit/render/LabelImageComposerTest.java`.
*/
TEST(LabelImageComposerTest, given_multibyteText_when_decoded_then_codePoints)
{
    // 1. Arrange
    const char* text = "a\xC3\xB1\xE2\x82\xAC\xF0\x9F\x98\x80";

    // Action
    java::ArrayList<long> codePoints = LabelImageComposer::decodeUtf8(text,
        (long)std::strlen(text));

    // Assert
    ASSERT_EQ(codePoints.size(), 4);
    EXPECT_EQ(codePoints.get(0), 0x61);
    EXPECT_EQ(codePoints.get(1), 0xF1);
    EXPECT_EQ(codePoints.get(2), 0x20AC);
    EXPECT_EQ(codePoints.get(3), 0x1F600);
}

TEST(LabelImageComposerTest, given_textWithZeroByte_when_decoded_then_endsThere)
{
    // 1. Arrange
    const char text[] = { 'a', 'b', 0, 'c' };

    // Action
    java::ArrayList<long> codePoints = LabelImageComposer::decodeUtf8(text, 4);

    // Assert
    ASSERT_EQ(codePoints.size(), 2);
    EXPECT_EQ(codePoints.get(0), 'a');
    EXPECT_EQ(codePoints.get(1), 'b');
}

TEST(LabelImageComposerTest, given_metrics_when_sizeComputed_then_marginsAddedAndAtLeastOne)
{
    // 1. Arrange
    int textWidth = 30;

    // Action
    int width = LabelImageComposer::calculateLabelWidth(textWidth);
    int height = LabelImageComposer::calculateLabelHeight(11, 3);

    // Assert
    EXPECT_EQ(width, 34);
    EXPECT_EQ(height, 18);
    EXPECT_EQ(LabelImageComposer::calculateLabelWidth(-10), 1);
}

TEST(LabelImageComposerTest, given_overlappingGlyphs_when_added_then_maximumCoverageClipped)
{
    // 1. Arrange
    int coverage[3 * 2] = { 0 };
    const unsigned char glyph[] = { 100, 200, 50, 10 };

    // Action
    LabelImageComposer::addGlyphCoverage(coverage, 3, 2, glyph, 2, 2, 2, 0, 0);
    LabelImageComposer::addGlyphCoverage(coverage, 3, 2, glyph, 2, 2, 2, 1, 1);
    LabelImageComposer::addGlyphCoverage(coverage, 3, 2, glyph, 2, 2, 2, -1, -1);

    // Assert
    // The second pass covers (1, 1) and (2, 1); the third only (0, 0)
    const int expected[] = { 100, 200, 0, 50, 100, 200 };
    for ( int i = 0; i < 6; i++ ) {
        EXPECT_EQ(coverage[i], expected[i]) << i;
    }
}

TEST(LabelImageComposerTest, given_coverage_when_composed_then_colorWithCoverageAlphaBottomRowFirst)
{
    // 1. Arrange
    const int coverage[] = { 255, 0, 128, 64 };
    ColorRgb color(1.0, 0.5, 0.0);

    // Action
    RGBAImageUncompressed* image =
        LabelImageComposer::composeCoverageImage(coverage, 2, 2, color);

    // Assert
    const unsigned char* rgba =
        reinterpret_cast<const unsigned char*>(image->getRawImage());
    EXPECT_EQ(image->getXSize(), 2);
    EXPECT_EQ(rgba[0], 255);
    EXPECT_EQ(rgba[1], 127);
    EXPECT_EQ(rgba[2], 0);
    // The first image row is the last coverage row
    EXPECT_EQ(rgba[3], 128);
    EXPECT_EQ(rgba[7], 64);
    EXPECT_EQ(rgba[11], 255);
    EXPECT_EQ(rgba[15], 0);
    delete image;
}
