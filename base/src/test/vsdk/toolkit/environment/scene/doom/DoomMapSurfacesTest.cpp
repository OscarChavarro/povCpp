#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/scene/doom/DoomMapSurfaces.h"
#include "vsdk/toolkit/environment/scene/doom/DoomMapSurfacesTestRooms.h"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/geometry/doom/wad/WadArchivePersistence.h"
#include "vsdk/toolkit/io/geometry/doom/DoomMapPersistence.h"
#include "vsdk/toolkit/io/image/doom/DoomMapMediaPersistence.h"
#include "vsdk/toolkit/media/RGBColorPalette.h"
#include "vsdk/toolkit/media/doom/DoomMapMedia.h"
#include "vsdk/toolkit/io/geometry/doom/wad/DoomTestWads.h"

/**
The tests of DoomMapSurfaces, with their helpers.
*/
class DoomMapSurfacesTest : public ::testing::Test, protected DoomMapSurfacesTestRooms
{
  protected:
    /**
    The surfaces of the image, in order
    */
    static java::ArrayList<DoomSurface> surfacesOf(const DoomMapSurfaces &surfaces, const char *image);

    /**
    The vertex and the texel of a quad of a wall: 0 and 1 at its bottom, from its start, 2 and 3 at its top
    */
    static void expectCorner(const DoomSurface &wall, int corner, double z, double column, double row);

    /**
    The surfaces of every map of a WAD file of the tests have their images
    */
    static void expectTheSurfacesHaveTheirImages(const char *fileName);
};

java::ArrayList<DoomSurface> DoomMapSurfacesTest::surfacesOf(const DoomMapSurfaces &surfaces, const char *image)
{
    java::ArrayList<DoomSurface> found;
    for (int i = 0; i < surfaces.getSurfaceCount(); i++)
    {
        if (surfaces.getSurface(i).getImage().equals(image))
        {
            found.add(surfaces.getSurface(i));
        }
    }
    return found;
}

void DoomMapSurfacesTest::expectCorner(const DoomSurface &wall, int corner, double z, double column, double row)
{
    EXPECT_DOUBLE_EQ(z, wall.getVertices().get(corner).z()) << "corner " << corner;
    EXPECT_DOUBLE_EQ(column, wall.getTexels().get(corner).x) << "corner " << corner;
    EXPECT_DOUBLE_EQ(row, wall.getTexels().get(corner).y) << "corner " << corner;
}

TEST_F(DoomMapSurfacesTest, TheSurfacesOfASectorAreItsFlatsAndTheWallsThatFaceIt)
{
    // Arrange
    const DoomMap map = rooms(0, "-", 0, false);
    DoomMapMedia *images = media();

    // Action
    const DoomMapSurfaces right = DoomMapSurfaces::ofSector(map, *images, 0);
    const DoomMapSurfaces left = DoomMapSurfaces::ofSector(map, *images, 1);

    // Assert: the right room has its floor, its ceiling and the upper and lower parts of the wall that faces it;
    // the left room only its floor and its ceiling, as nothing of the wall faces it
    EXPECT_EQ(4, right.getSurfaceCount());
    EXPECT_EQ(1, surfacesOf(right, "FLOOR").size());
    EXPECT_EQ(1, surfacesOf(right, "CEIL").size());
    EXPECT_EQ(1, surfacesOf(right, "UP").size());
    EXPECT_EQ(1, surfacesOf(right, "LOW").size());
    EXPECT_DOUBLE_EQ(0.0, surfacesOf(right, "FLOOR").get(0).getVertices().get(0).z()) << "floor";
    EXPECT_EQ(2, left.getSurfaceCount());
    EXPECT_DOUBLE_EQ(16.0, surfacesOf(left, "FLOOR").get(0).getVertices().get(0).z()) << "floor";
    EXPECT_DOUBLE_EQ(96.0, surfacesOf(left, "CEIL").get(0).getVertices().get(0).z()) << "ceiling";
    delete images;
}

TEST_F(DoomMapSurfacesTest, TheMapWithoutASectorHasAllTheOtherSurfaces)
{
    // Arrange
    const DoomMap map = rooms(0, "-", 0, false);
    DoomMapMedia *images = media();

    // Action
    const DoomMapSurfaces whole(map, *images);
    const DoomMapSurfaces withoutRight = DoomMapSurfaces::withoutSector(map, *images, 0);
    const DoomMapSurfaces withoutLeft = DoomMapSurfaces::withoutSector(map, *images, 1);

    // Assert: each one is the whole map less the surfaces of its sector
    EXPECT_EQ(6, whole.getSurfaceCount());
    EXPECT_EQ(2, withoutRight.getSurfaceCount());
    EXPECT_EQ(0, surfacesOf(withoutRight, "UP").size());
    EXPECT_DOUBLE_EQ(16.0, surfacesOf(withoutRight, "FLOOR").get(0).getVertices().get(0).z()) << "floor";
    EXPECT_EQ(4, withoutLeft.getSurfaceCount());
    EXPECT_EQ(1, surfacesOf(withoutLeft, "LOW").size());
    delete images;
}

TEST_F(DoomMapSurfacesTest, given_twoRooms_when_surfacesOfSomeSectors_then_theyAreThoseOfEachSectorAndTheRestIsWithout)
{
    // Arrange
    const DoomMap map = rooms(0, "-", 0, false);
    DoomMapMedia *images = media();
    java::ArrayList<int> right;
    right.add(0);
    java::ArrayList<int> both;
    both.add(1);
    both.add(0);
    both.add(7);

    // Action
    const DoomMapSurfaces ofRight = DoomMapSurfaces::ofSectors(map, *images, right);
    const DoomMapSurfaces ofBoth = DoomMapSurfaces::ofSectors(map, *images, both);
    const DoomMapSurfaces withoutRight = DoomMapSurfaces::withoutSectors(map, *images, right);
    const DoomMapSurfaces withoutBoth = DoomMapSurfaces::withoutSectors(map, *images, both);

    // Assert: as ofSector and withoutSector for one sector; a sector out of the map is ignored
    EXPECT_EQ(4, ofRight.getSurfaceCount());
    EXPECT_EQ(6, ofBoth.getSurfaceCount());
    EXPECT_EQ(2, withoutRight.getSurfaceCount());
    EXPECT_EQ(0, withoutBoth.getSurfaceCount());
    delete images;
}

TEST_F(DoomMapSurfacesTest, PegsTheUpperAndTheLowerPartsAsTheEngine)
{
    // Arrange
    DoomMapMedia *images = media();

    // Action
    const DoomMapSurfaces surfaces(rooms(0, "-", 4, false), *images);

    // Assert: the upper part stands on the ceiling behind (96 + 64), the lower
    // part starts at the floor behind (16), both 4 rows down; the line is 128
    // long and starts at the column 8
    const java::ArrayList<DoomSurface> upper = surfacesOf(surfaces, "UP");
    const java::ArrayList<DoomSurface> lower = surfacesOf(surfaces, "LOW");
    ASSERT_EQ(1, upper.size());
    ASSERT_EQ(1, lower.size());
    expectCorner(upper.get(0), 0, 96.0, 8.0, 68.0);
    expectCorner(upper.get(0), 2, 128.0, 136.0, 36.0);
    expectCorner(lower.get(0), 0, 0.0, 8.0, 20.0);
    expectCorner(lower.get(0), 2, 16.0, 136.0, 4.0);
    EXPECT_EQ(DoomSurface::WALL, upper.get(0).getKind());
    // Along the y axis, a bit brighter than the sector
    EXPECT_EQ(160 + DoomMapSurfaces::WALL_CONTRAST, upper.get(0).getLightLevel());
    delete images;
}

TEST_F(DoomMapSurfacesTest, UnpeggedPartsStartAtTheCeilingInFront)
{
    // Arrange
    DoomMapMedia *images = media();

    // Action
    const DoomMapSurfaces surfaces(
        rooms(DoomLineFlagUtil::getMask(DoomLineFlag::UPPER_TEXTURE_UNPEGGED) |
              DoomLineFlagUtil::getMask(DoomLineFlag::LOWER_TEXTURE_UNPEGGED), "-", 0, false), *images);

    // Assert
    const java::ArrayList<DoomSurface> upper = surfacesOf(surfaces, "UP");
    const java::ArrayList<DoomSurface> lower = surfacesOf(surfaces, "LOW");
    ASSERT_EQ(1, upper.size());
    ASSERT_EQ(1, lower.size());
    expectCorner(upper.get(0), 3, 128.0, 8.0, 0.0);
    expectCorner(upper.get(0), 0, 96.0, 8.0, 32.0);
    expectCorner(lower.get(0), 3, 16.0, 8.0, 112.0);
    expectCorner(lower.get(0), 0, 0.0, 8.0, 128.0);
    delete images;
}

TEST_F(DoomMapSurfacesTest, AMaskedTextureIsShownOnceWithItsOpaqueRuns)
{
    // Arrange
    DoomMapMedia *images = media();

    // Action: the texture hangs from the lower ceiling (96)
    const DoomMapSurfaces surfaces(rooms(0, "MASK", 0, false), *images);

    // Assert: columns 8 to 136 of a texture 4 wide: the column 0 of the
    // texture at 8, its column 1 hidden, two runs of its column 2, and its
    // column 3 joined with the column 0 that follows; 8 rows down to 88
    const java::ArrayList<DoomSurface> masked = surfacesOf(surfaces, "MASK");
    ASSERT_EQ(97, masked.size());
    expectCorner(masked.get(0), 0, 88.0, 8.0, 8.0);
    expectCorner(masked.get(0), 2, 96.0, 9.0, 0.0);
    expectCorner(masked.get(1), 0, 94.0, 10.0, 2.0);
    expectCorner(masked.get(1), 2, 96.0, 11.0, 0.0);
    expectCorner(masked.get(2), 0, 88.0, 10.0, 8.0);
    expectCorner(masked.get(2), 2, 92.0, 11.0, 4.0);
    expectCorner(masked.get(3), 0, 88.0, 11.0, 8.0);
    expectCorner(masked.get(3), 2, 96.0, 13.0, 0.0);
    // The column 13 is 5 map units from the start of the seg, at (64, 0)
    EXPECT_DOUBLE_EQ(5.0, masked.get(3).getVertices().get(1).y());
    delete images;
}

TEST_F(DoomMapSurfacesTest, AnUnpeggedMaskedTextureStandsOnTheHigherFloorCutToTheOpening)
{
    // Arrange
    DoomMapMedia *images = media();

    // Action: from 16 + 8 + 4 down to 16 + 4, the rows 0 to 3 under 24
    const DoomMapSurfaces surfaces(
        rooms(DoomLineFlagUtil::getMask(DoomLineFlag::LOWER_TEXTURE_UNPEGGED), "MASK", 4, false), *images);

    // Assert
    const java::ArrayList<DoomSurface> masked = surfacesOf(surfaces, "MASK");
    ASSERT_GT(masked.size(), 0);
    expectCorner(masked.get(0), 0, 20.0, 8.0, 8.0);
    expectCorner(masked.get(0), 2, 28.0, 9.0, 0.0);
    delete images;
}

TEST_F(DoomMapSurfacesTest, FlatsAreAlignedToTheGridAndTheSkyIsNotDrawn)
{
    // Arrange
    DoomMapMedia *images = media();

    // Action
    const DoomMapSurfaces plain(rooms(0, "-", 0, false), *images);
    const DoomMapSurfaces sky(rooms(0, "-", 0, true), *images);

    // Assert: a floor and a ceiling for each room; under the sky, no ceilings
    // and no upper part between them
    EXPECT_EQ(2, surfacesOf(plain, "FLOOR").size());
    EXPECT_EQ(2, surfacesOf(plain, "CEIL").size());
    EXPECT_EQ(2, surfacesOf(sky, "FLOOR").size());
    EXPECT_EQ(0, surfacesOf(sky, "F_SKY1").size());
    EXPECT_EQ(0, surfacesOf(sky, "UP").size());
    const java::ArrayList<DoomSurface> floors = surfacesOf(plain, "FLOOR");
    const DoomSurface &floor = floors.get(0);
    for (int i = 0; i < floor.getVertices().size(); i++)
    {
        EXPECT_DOUBLE_EQ(floor.getVertices().get(i).x(), floor.getTexels().get(i).x);
        EXPECT_DOUBLE_EQ(-floor.getVertices().get(i).y(), floor.getTexels().get(i).y);
    }
    EXPECT_TRUE(floor.isFlat());
    delete images;
}

void DoomMapSurfacesTest::expectTheSurfacesHaveTheirImages(const char *fileName)
{
    // Arrange
    const java::String path = DoomTestWads::pathOf(fileName);
    FilePersistenceElement *in = FilePersistenceElement::open(path.c_str(), FilePersistenceElement::OPEN_READ);
    if (in == nullptr)
    {
        GTEST_SKIP() << DoomTestWads::notFound(fileName).c_str();
    }
    const WadDirectory directory = WadArchivePersistence::importDirectory(*in);
    const java::ArrayList<int> maps = DoomMapPersistence::findMaps(directory);

    for (int m = 0; m < maps.size(); m++)
    {
        // Action
        const DoomMap map =
            DoomMapPersistence::importMap(*in, directory, maps.get(m), DoomSkyBackground("F_SKY1", "SKY1"));
        DoomMapMedia *images = DoomMapMediaPersistence::importMedia(*in, directory, map);
        const DoomMapSurfaces surfaces(map, *images);

        // Assert: every image named is in the media
        ASSERT_GT(surfaces.getSurfaceCount(), 0) << map.getName().c_str();
        for (int i = 0; i < surfaces.getSurfaceCount(); i++)
        {
            const DoomSurface &surface = surfaces.getSurface(i);
            ASSERT_EQ(surface.getVertices().size(), surface.getTexels().size());
            ASSERT_GE(surface.getVertices().size(), 3);
            if (!surface.getImage().isEmpty())
            {
                const DoomPicture &image =
                    surface.isFlat() ? images->getFlat(surface.getImage()) : images->getTexture(surface.getImage());
                EXPECT_FALSE(image.isEmpty()) << map.getName().c_str() << " " << surface.getImage().c_str();
            }
        }
        delete images;
    }
    in->close();
    delete in;
}
TEST_F(DoomMapSurfacesTest, TheSurfacesOfTheMapsOfTheDoomWadHaveTheirImages)
{
    expectTheSurfacesHaveTheirImages("doom.wad");
}

TEST_F(DoomMapSurfacesTest, TheSurfacesOfTheMapsOfTheSharewareWadHaveTheirImages)
{
    expectTheSurfacesHaveTheirImages("doomShareware.wad");
}

TEST_F(DoomMapSurfacesTest, TheSurfacesOfSomeLeavesAreTheirFlatsAndTheWallsOfTheirSegs)
{
    // Arrange: the leaf 0 is the right room, with the seg that faces it
    const DoomMap map = rooms(0, "-", 0, false);
    DoomMapMedia *images = media();
    java::ArrayList<int> right;
    right.add(0);
    java::ArrayList<int> both;
    both.add(0);
    both.add(1);

    // Action
    const DoomMapSurfaces ofRight = DoomMapSurfaces::ofLeaves(map, *images, right);
    const DoomMapSurfaces withoutRight = DoomMapSurfaces::withoutLeaves(map, *images, right);
    const DoomMapSurfaces withoutBoth = DoomMapSurfaces::withoutLeaves(map, *images, both);

    // Assert: as the sector of the right room, and the rest of the map
    EXPECT_EQ(4, ofRight.getSurfaceCount());
    EXPECT_EQ(1, surfacesOf(ofRight, "UP").size());
    EXPECT_EQ(1, surfacesOf(ofRight, "LOW").size());
    EXPECT_EQ(2, withoutRight.getSurfaceCount());
    EXPECT_DOUBLE_EQ(16.0, surfacesOf(withoutRight, "FLOOR").get(0).getVertices().get(0).z()) << "floor";
    EXPECT_EQ(0, withoutBoth.getSurfaceCount());
    delete images;
}
