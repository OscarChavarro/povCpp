#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/media/RGBColorPalette.h"
#include "vsdk/toolkit/media/doom/DoomColorMap.h"
#include "vsdk/toolkit/render/doom/DoomColorMapPainter.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"

/*
C++ counterpart of Java's `DoomColorMapPainterTest`: the HUD of a light map
over a viewport of 1000 x 500 pixels, for a palette of 4 colors: both bars
are 400 pixels high from y = 50 and 24 pixels wide, A from x = 856 and B
from x = 928, and each band is 100 pixels high.
*/
namespace {

const double EPS = 1.0e-9;
const int WIDTH = 1000;
const int HEIGHT = 500;
const ColorRgb RED(1, 0, 0);
const ColorRgb GREEN(0, 1, 0);
const ColorRgb BLUE(0, 0, 1);
const ColorRgb WHITE(1, 1, 1);

void initPalette(RGBColorPalette& palette)
{
    palette.init(4);
    palette.setColorAt(0, RED.r(), RED.g(), RED.b());
    palette.setColorAt(1, GREEN.r(), GREEN.g(), GREEN.b());
    palette.setColorAt(2, BLUE.r(), BLUE.g(), BLUE.b());
    palette.setColorAt(3, WHITE.r(), WHITE.g(), WHITE.b());
}

/// A map that darkens every color to the next one, and the last to the first
DoomColorMap createMap()
{
    java::ArrayList<unsigned char> indexes;
    indexes.add(1);
    indexes.add(2);
    indexes.add(3);
    indexes.add(0);
    return DoomColorMap(indexes);
}

/**
Whether a color that getColorAt gave is the expected one; the color is deleted
*/
bool sameColor(const ColorRgb* actual, const ColorRgb& expected)
{
    const bool same = actual != nullptr && actual->distance(expected) == 0.0;
    delete actual;
    return same;
}

}

TEST(DoomColorMapPainterTest, given_paletteAndMap_when_remapped_then_eachColorTakesTheColorOfItsIndex)
{
    // 1. Arrange
    RGBColorPalette palette;
    initPalette(palette);

    // Action
    RGBColorPalette* remapped = createMap().remap(palette);

    // Assert
    ASSERT_EQ(remapped->size(), 4);
    EXPECT_TRUE(sameColor(remapped->getColorAt(0), GREEN));
    EXPECT_TRUE(sameColor(remapped->getColorAt(1), BLUE));
    EXPECT_TRUE(sameColor(remapped->getColorAt(2), WHITE));
    EXPECT_TRUE(sameColor(remapped->getColorAt(3), RED));
    EXPECT_TRUE(sameColor(palette.getColorAt(0), RED));
    delete remapped;
}

TEST(DoomColorMapPainterTest, given_paletteAndMap_when_painted_then_barsAOfThePaletteAndBOfTheMap)
{
    // 1. Arrange
    RGBColorPalette palette;
    initPalette(palette);
    Gizmo2DDrawList list;

    // Action
    DoomColorMapPainter::paint(&list, &palette, createMap(), WIDTH, HEIGHT);

    // Assert
    java::ArrayList<Gizmo2DDrawList::Primitive> primitives = list.getPrimitivesInDrawingOrder();
    ASSERT_EQ(primitives.size(), 2 * (4 + 4) + 2 + 7);
    const Gizmo2DDrawList::Primitive& firstOfA = primitives.get(0);
    EXPECT_NEAR(firstOfA.getX(0), 856, EPS);
    EXPECT_NEAR(firstOfA.getY(0), 50, EPS);
    EXPECT_EQ(firstOfA.getColor().distance(RED), 0.0);
    const Gizmo2DDrawList::Primitive& firstOfB = primitives.get(8);
    EXPECT_NEAR(firstOfB.getX(0), 928, EPS);
    EXPECT_EQ(firstOfB.getColor().distance(GREEN), 0.0);
    const Gizmo2DDrawList::Primitive& a = primitives.get(16);
    EXPECT_STREQ(a.getText().c_str(), "A");
    EXPECT_NEAR(a.getX(0), 868, EPS);
    EXPECT_NEAR(a.getY(0), 25, EPS);
    const Gizmo2DDrawList::Primitive& b = primitives.get(17);
    EXPECT_STREQ(b.getText().c_str(), "B");
    EXPECT_NEAR(b.getX(0), 940, EPS);
    const Gizmo2DDrawList::Primitive& arrowTail = primitives.get(18);
    EXPECT_EQ(arrowTail.getKind(), Gizmo2DDrawList::Kind::LINE);
    EXPECT_NEAR(arrowTail.getX(0), 890, EPS);
    EXPECT_NEAR(arrowTail.getY(0), 22, EPS);
    const Gizmo2DDrawList::Primitive& arrowTip = primitives.get(21);
    EXPECT_NEAR(arrowTip.getX(0), 918, EPS);
    EXPECT_NEAR(arrowTip.getY(0), 25, EPS);
}

TEST(DoomColorMapPainterTest, given_emptyPalette_when_painted_then_nothing)
{
    // 1. Arrange
    RGBColorPalette palette;
    palette.init(0);
    Gizmo2DDrawList list;

    // Action
    DoomColorMapPainter::paint(&list, &palette, createMap(), WIDTH, HEIGHT);

    // Assert
    EXPECT_TRUE(list.isEmpty());
}
