#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/media/RGBColorPalette.h"
#include "vsdk/toolkit/render/RGBColorPalettePainter.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"
#include "vsdk/toolkit/render/gizmo/InputGizmo2DPainter.h"

/*
C++ counterpart of Java's `RGBColorPalettePainterTest`: the HUD bar of a
palette of 4 colors over a viewport of 1000 x 500 pixels; the bar is 400
pixels high from y = 50, 24 pixels wide from x = 928, and each band is 100
pixels high.
*/
namespace {

const double EPS = 1.0e-9;
const int WIDTH = 1000;
const int HEIGHT = 500;

/// Ten pixels per character, twenty of height
class FixedWidthMeasurer : public InputGizmo2DPainter::TextMeasurer {
public:
    FixedWidthMeasurer() {}

    virtual int getTextWidth(const java::String& text, int /*fontSize*/) const override
    {
        return 10 * static_cast<int>(text.length());
    }

    virtual int getTextHeight(int /*fontSize*/) const override
    {
        return 20;
    }
};

const FixedWidthMeasurer MEASURER;

void initPalette(RGBColorPalette& palette)
{
    palette.init(4);
    palette.setColorAt(2, 1.0, 0.0, 0.0);
}

}

TEST(RGBColorPalettePainterTest, given_paletteWithoutSelection_when_painted_then_bandsFrameAndName)
{
    // 1. Arrange
    RGBColorPalette palette;
    Gizmo2DDrawList list;
    initPalette(palette);

    // Action
    RGBColorPalettePainter::paint(&list, &palette, "palette[0]", -1, WIDTH, HEIGHT, MEASURER);

    // Assert
    java::ArrayList<Gizmo2DDrawList::Primitive> primitives = list.getPrimitivesInDrawingOrder();
    ASSERT_EQ(primitives.size(), 4 + 4 + 1);
    const Gizmo2DDrawList::Primitive& band = primitives.get(2);
    EXPECT_EQ(band.getKind(), Gizmo2DDrawList::Kind::POLYGON);
    EXPECT_NEAR(band.getX(0), 928, EPS);
    EXPECT_NEAR(band.getY(0), 250, EPS);
    EXPECT_NEAR(band.getY(2), 350, EPS);
    EXPECT_EQ(band.getColor().distance(ColorRgb(1, 0, 0)), 0.0);
    const Gizmo2DDrawList::Primitive& frameTop = primitives.get(4);
    EXPECT_EQ(frameTop.getKind(), Gizmo2DDrawList::Kind::LINE);
    EXPECT_NEAR(frameTop.getX(0), 926, EPS);
    EXPECT_NEAR(frameTop.getY(0), 48, EPS);
    const Gizmo2DDrawList::Primitive& name = primitives.get(8);
    EXPECT_EQ(name.getKind(), Gizmo2DDrawList::Kind::LABEL);
    EXPECT_STREQ(name.getText().c_str(), "palette[0]");
    EXPECT_NEAR(name.getX(0), 940, EPS);
    EXPECT_NEAR(name.getY(0), 25, EPS);
}

TEST(RGBColorPalettePainterTest, given_selectedColor_when_painted_then_twoTrianglesPointToItsBand)
{
    // 1. Arrange
    RGBColorPalette palette;
    Gizmo2DDrawList list;
    initPalette(palette);

    // Action
    RGBColorPalettePainter::paint(&list, &palette, "palette[3]", 2, WIDTH, HEIGHT, MEASURER);

    // Assert
    java::ArrayList<Gizmo2DDrawList::Primitive> primitives = list.getPrimitivesInDrawingOrder();
    ASSERT_EQ(primitives.size(), 2 + 4 + 4 + 2);
    const Gizmo2DDrawList::Primitive& before = primitives.get(0);
    EXPECT_FALSE(before.isOverlay());
    EXPECT_NEAR(before.getX(1), 922, EPS);
    EXPECT_NEAR(before.getY(1), 300, EPS);
    const Gizmo2DDrawList::Primitive& after = primitives.get(1);
    EXPECT_NEAR(after.getX(1), 958, EPS);
    EXPECT_NEAR(after.getY(1), 300, EPS);
    const Gizmo2DDrawList::Primitive& code = primitives.get(11);
    EXPECT_STREQ(code.getText().c_str(), "#FF0000");
    EXPECT_NEAR(code.getX(0), 869, EPS);
    EXPECT_NEAR(code.getY(0), 300, EPS);
}

TEST(RGBColorPalettePainterTest, given_colors_when_coded_then_twoUppercaseHexadecimalDigitsPerComponent)
{
    // 1. Arrange
    const ColorRgb doomRed(171 / 255.0, 15 / 255.0, 0.0);

    // Action
    const java::String code = RGBColorPalettePainter::colorCode(doomRed);

    // Assert
    EXPECT_STREQ(code.c_str(), "#AB0F00");
    EXPECT_STREQ(RGBColorPalettePainter::colorCode(ColorRgb(1, 1, 1)).c_str(), "#FFFFFF");
    EXPECT_STREQ(RGBColorPalettePainter::colorCode(ColorRgb(-0.5, 0.5, 2)).c_str(), "#0080FF");
}

TEST(RGBColorPalettePainterTest, given_colorOutOfThePalette_when_painted_then_noTriangles)
{
    // 1. Arrange
    RGBColorPalette palette;
    Gizmo2DDrawList list;
    initPalette(palette);

    // Action
    RGBColorPalettePainter::paint(&list, &palette, "palette[0]", 4, WIDTH, HEIGHT, MEASURER);

    // Assert
    EXPECT_EQ(list.getPrimitivesInDrawingOrder().size(), 4 + 4 + 1);
}

TEST(RGBColorPalettePainterTest, given_emptyPalette_when_painted_then_nothing)
{
    // 1. Arrange
    RGBColorPalette palette;
    palette.init(0);
    Gizmo2DDrawList list;

    // Action
    RGBColorPalettePainter::paint(&list, &palette, "palette[0]", 0, WIDTH, HEIGHT, MEASURER);

    // Assert
    EXPECT_TRUE(list.isEmpty());
}
