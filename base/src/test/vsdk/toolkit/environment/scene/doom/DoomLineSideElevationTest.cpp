#include <gtest/gtest.h>

#include "java/lang/Double.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapDynamicState.h"
#include "vsdk/toolkit/environment/scene/doom/DoomLineSideElevation.h"
#include "vsdk/toolkit/environment/scene/doom/DoomMapSurfaces.h"
#include "vsdk/toolkit/environment/scene/doom/DoomMapSurfacesTestRooms.h"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/geometry/doom/DoomMapPersistence.h"
#include "vsdk/toolkit/io/geometry/doom/wad/DoomTestWads.h"
#include "vsdk/toolkit/io/geometry/doom/wad/WadArchivePersistence.h"
#include "vsdk/toolkit/io/image/doom/DoomMapMediaPersistence.h"
#include "vsdk/toolkit/render/doom/DoomLineSideElevationPainter.h"

/**
The tests of DoomLineSideElevation, with the rooms of DoomMapSurfacesTest.
*/
class DoomLineSideElevationTest : public ::testing::Test, protected DoomMapSurfacesTestRooms
{
  protected:
    DoomMapMedia *images;
    DoomLineSideElevation *elevation;

    DoomLineSideElevationTest();
    ~DoomLineSideElevationTest() override;
    static void expectPlace(const DoomLineSideElevationPart &part, double start, double end, double bottom,
                            double top);
};

DoomLineSideElevationTest::DoomLineSideElevationTest()
    : images(media()), elevation(nullptr)
{
}

DoomLineSideElevationTest::~DoomLineSideElevationTest()
{
    delete elevation;
    delete images;
}

void DoomLineSideElevationTest::expectPlace(const DoomLineSideElevationPart &part, double start, double end,
                                            double bottom, double top)
{
    EXPECT_DOUBLE_EQ(start, part.getStart());
    EXPECT_DOUBLE_EQ(end, part.getEnd());
    EXPECT_DOUBLE_EQ(bottom, part.getBottom());
    EXPECT_DOUBLE_EQ(top, part.getTop());
}

TEST_F(DoomLineSideElevationTest, ASideOfALineOfTwoSidesHasItsUpperAndItsLowerParts)
{
    // Action
    elevation = DoomLineSideElevation::ofLineSide(rooms(0, "-", 4, false), *images, 0);

    // Assert: as long as the line and as high as the room in front, with the opening from 16 to 96
    ASSERT_NE(elevation, nullptr);
    EXPECT_DOUBLE_EQ(128.0, elevation->getLength());
    EXPECT_DOUBLE_EQ(0.0, elevation->getFloor());
    EXPECT_DOUBLE_EQ(128.0, elevation->getHeight());
    ASSERT_EQ(2, elevation->getParts().size());
    const DoomLineSideElevationPart &upper = elevation->getParts().get(0);
    EXPECT_STREQ("UP", upper.getImage().c_str());
    expectPlace(upper, 0.0, 128.0, 96.0, 128.0);
    EXPECT_DOUBLE_EQ(8.0, upper.getFirstColumn());
    EXPECT_DOUBLE_EQ(136.0, upper.getLastColumn());
    EXPECT_DOUBLE_EQ(68.0, upper.getBottomRow());
    EXPECT_DOUBLE_EQ(36.0, upper.getTopRow());
    EXPECT_FALSE(upper.isScrolling());
    EXPECT_STREQ("LOW", elevation->getParts().get(1).getImage().c_str());
    expectPlace(elevation->getParts().get(1), 0.0, 128.0, 0.0, 16.0);
}

TEST_F(DoomLineSideElevationTest, TheNamesOfTheTexturesAreAtTheMiddleOfTheirParts)
{
    // Arrange: the upper part goes from 96 to 128 and the lower one from 0 to 16; the middle has no texture
    elevation = DoomLineSideElevation::ofLineSide(rooms(0, "-", 4, false), *images, 0);
    ASSERT_NE(elevation, nullptr);
    const int top = DoomLineSideElevationPainter::MARGIN + DoomLineSideElevationPainter::NAME_HEIGHT;
    double large[3];
    double small[3];

    // Action: with 2 pixels for each map unit, and so small that both names would overlap
    DoomLineSideElevationPainter::calculateTextureNameHeights(*elevation, 2.0, large);
    DoomLineSideElevationPainter::calculateTextureNameHeights(*elevation, 0.125, small);

    // Assert
    EXPECT_STREQ("UP", elevation->getTextureName(DoomMapDynamicState::UPPER).c_str());
    EXPECT_STREQ("-", elevation->getTextureName(DoomMapDynamicState::MIDDLE).c_str());
    EXPECT_STREQ("LOW", elevation->getTextureName(DoomMapDynamicState::LOWER).c_str());
    EXPECT_DOUBLE_EQ(top + 32.0, large[DoomMapDynamicState::UPPER]);
    EXPECT_TRUE(java::Double::isNaN(large[DoomMapDynamicState::MIDDLE]));
    EXPECT_DOUBLE_EQ(top + 240.0, large[DoomMapDynamicState::LOWER]);
    EXPECT_DOUBLE_EQ(small[DoomMapDynamicState::UPPER] + DoomLineSideElevationPainter::NAME_STEP,
                     small[DoomMapDynamicState::LOWER]);
}

TEST_F(DoomLineSideElevationTest, TheBackSideOfTheStepHasNoParts)
{
    // Action: the room behind is higher and deeper, so nothing hides it
    elevation = DoomLineSideElevation::ofLineSide(rooms(0, "-", 4, false), *images, 1);

    // Assert
    ASSERT_NE(elevation, nullptr);
    EXPECT_DOUBLE_EQ(80.0, elevation->getHeight());
    EXPECT_EQ(0, elevation->getParts().size());
}

TEST_F(DoomLineSideElevationTest, AMaskedPartIsInItsPlace)
{
    // Action: MASK (4 x 8) stands on the higher floor (16)
    elevation = DoomLineSideElevation::ofLineSide(
        rooms(DoomLineFlagUtil::getMask(DoomLineFlag::LOWER_TEXTURE_UNPEGGED), "MASK", 0, false), *images, 0);

    // Assert: after the upper and the lower parts, its first column from 16 to 24
    ASSERT_NE(elevation, nullptr);
    ASSERT_GT(elevation->getParts().size(), 2);
    const DoomLineSideElevationPart &first = elevation->getParts().get(2);
    EXPECT_STREQ("MASK", first.getImage().c_str());
    expectPlace(first, 0.0, 1.0, 16.0, 24.0);
    EXPECT_DOUBLE_EQ(0.0, first.getTopRow());
    EXPECT_DOUBLE_EQ(8.0, first.getBottomRow());
}

TEST_F(DoomLineSideElevationTest, TheSideThatNoLineHasGivesNone)
{
    // Action and assert
    elevation = DoomLineSideElevation::ofLineSide(rooms(0, "-", 4, false), *images, 7);
    EXPECT_EQ(elevation, nullptr);
}

TEST_F(DoomLineSideElevationTest, TheComputersOfE1M1ScrollInTheirFrontSide)
{
    // Arrange
    const java::String path = DoomTestWads::pathOf("doom.wad");
    FilePersistenceElement *in = FilePersistenceElement::open(path.c_str(), FilePersistenceElement::OPEN_READ);
    if (in == nullptr)
    {
        GTEST_SKIP() << DoomTestWads::notFound("doom.wad").c_str();
    }
    const WadDirectory directory = WadArchivePersistence::importDirectory(*in);
    const DoomMap map = DoomMapPersistence::importMap(*in, directory, directory.findLump("E1M1"),
                                                      DoomSkyBackground("F_SKY1", "SKY1"));
    DoomMapMedia *imagesOfTheMap = DoomMapMediaPersistence::importMedia(*in, directory, map);
    in->close();
    delete in;

    // Action: the line 348 has the special 48 and the sides 483 and 484
    elevation = DoomLineSideElevation::ofLineSide(map, *imagesOfTheMap, 483);
    const DoomLineSideElevation *still = DoomLineSideElevation::ofLineSide(map, *imagesOfTheMap, 0);
    const DoomMapSurfaces surfaces(map, *imagesOfTheMap);
    bool scrollingSurfaces = false;
    for (int i = 0; i < surfaces.getSurfaceCount(); i++)
    {
        scrollingSurfaces = scrollingSurfaces || surfaces.getSurface(i).isScrolling();
    }
    delete imagesOfTheMap;

    // Assert
    ASSERT_NE(elevation, nullptr);
    ASSERT_NE(still, nullptr);
    EXPECT_STREQ("TEKWALL1", elevation->getParts().get(0).getImage().c_str());
    EXPECT_TRUE(elevation->getParts().get(0).isScrolling());
    EXPECT_TRUE(scrollingSurfaces);
    EXPECT_FALSE(still->getParts().get(0).isScrolling());
    delete still;
}
