#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/doom/DoomSector.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomSkyBackground.h"
#include "vsdk/toolkit/render/doom/DoomSectorFlatsPainter.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"

/*
C++ counterpart of Java's `DoomSectorFlatsPainterTest`.
*/
namespace {

/// Ten pixels for each character
class CharacterMeasurer : public InputGizmo2DPainter::TextMeasurer {
  public:
    int getTextWidth(const java::String& text, int /*fontSize*/) const override
    {
        return 10 * text.length();
    }

    int getTextHeight(int fontSize) const override
    {
        return fontSize;
    }
};

}

TEST(DoomSectorFlatsPainterTest, TheCeilingIsOverTheFloorInTheUpperLeftCorner)
{
    // Action
    double ceiling[4];
    double floor[4];
    DoomSectorFlatsPainter::calculateRectangle(DoomSectorFlatsPainter::CEILING, 1000, 500, ceiling);
    DoomSectorFlatsPainter::calculateRectangle(DoomSectorFlatsPainter::FLOOR, 1000, 500, floor);

    // Assert: squares of 0.22 of the height, each one under its name
    EXPECT_DOUBLE_EQ(24.0, ceiling[0]);
    EXPECT_DOUBLE_EQ(24.0 + 32.0, ceiling[1]);
    EXPECT_DOUBLE_EQ(24.0 + 110.0, ceiling[2]);
    EXPECT_DOUBLE_EQ(24.0 + 32.0 + 110.0, ceiling[3]);
    EXPECT_DOUBLE_EQ(ceiling[3] + 32.0, floor[1]);
    EXPECT_DOUBLE_EQ(floor[1] + 110.0, floor[3]);
}

TEST(DoomSectorFlatsPainterTest, TheNamesSayWhichFlatTheyAre)
{
    // Arrange
    const DoomSector sector(0, 128, "FLOOR4_8", "", 160, 0, 0);
    const DoomSkyBackground sky("F_SKY1", "SKY1");

    // Action and assert
    EXPECT_STREQ("Ceiling: -",
                 DoomSectorFlatsPainter::getLabel(sector, DoomSectorFlatsPainter::CEILING, sky).c_str());
    EXPECT_STREQ("Floor: FLOOR4_8",
                 DoomSectorFlatsPainter::getLabel(sector, DoomSectorFlatsPainter::FLOOR, sky).c_str());
}

TEST(DoomSectorFlatsPainterTest, TheFlatOfTheSkyShowsTheTextureOfTheSky)
{
    // Arrange
    const DoomSector sector(0, 128, "FLOOR4_8", "f_sky1", 160, 0, 0);
    const DoomSkyBackground sky("F_SKY1", "SKY1");

    // Action and assert
    EXPECT_STREQ("Ceiling: f_sky1 (sky SKY1)",
                 DoomSectorFlatsPainter::getLabel(sector, DoomSectorFlatsPainter::CEILING, sky).c_str());
    EXPECT_STREQ("SKY1", DoomSectorFlatsPainter::getImageName(sector, DoomSectorFlatsPainter::CEILING, sky).c_str());
    EXPECT_STREQ("FLOOR4_8",
                 DoomSectorFlatsPainter::getImageName(sector, DoomSectorFlatsPainter::FLOOR, sky).c_str());
}

TEST(DoomSectorFlatsPainterTest, AWideImageShowsTheSquareOfItsLeft)
{
    // Action
    double flat[4];
    double sky[4];
    DoomSectorFlatsPainter::calculateTextureCoordinates(64, 64, flat);
    DoomSectorFlatsPainter::calculateTextureCoordinates(256, 128, sky);

    // Assert
    EXPECT_DOUBLE_EQ(1.0, flat[2]);
    EXPECT_DOUBLE_EQ(0.0, flat[3]);
    EXPECT_DOUBLE_EQ(0.5, sky[2]);
    EXPECT_DOUBLE_EQ(0.0, sky[3]);
}

TEST(DoomSectorFlatsPainterTest, EachFlatHasItsFrameAndItsName)
{
    // Arrange
    Gizmo2DDrawList list;
    CharacterMeasurer measurer;

    // Action
    DoomSectorFlatsPainter::paintFrame(&list, DoomSector(0, 128, "FLOOR4_8", "CEIL3_5", 160, 0, 0),
                                       DoomSkyBackground("F_SKY1", "SKY1"), 1000, 500, &measurer);

    // Assert: four lines, a black box and a label for each flat
    int lines = 0;
    int labels = 0;
    const java::ArrayList<Gizmo2DDrawList::Primitive> primitives = list.getPrimitivesInDrawingOrder();
    for ( int i = 0; i < primitives.size(); i++ ) {
        if ( primitives.get(i).getKind() == Gizmo2DDrawList::Kind::LINE ) {
            lines++;
        }
        if ( primitives.get(i).getKind() == Gizmo2DDrawList::Kind::LABEL ) {
            labels++;
        }
    }
    EXPECT_EQ(8, lines);
    EXPECT_EQ(2, labels);
}
