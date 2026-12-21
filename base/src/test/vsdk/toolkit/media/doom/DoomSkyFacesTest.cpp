#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/media/RGBAImageUncompressed.h"
#include "vsdk/toolkit/media/RGBAPixel.h"
#include "vsdk/toolkit/media/RGBColorPalette.h"
#include "vsdk/toolkit/media/doom/DoomPicture.h"
#include "vsdk/toolkit/media/doom/DoomSkyFaces.h"

/**
The tests of DoomSkyFaces, with their helpers.
*/
class DoomSkyFacesTest : public ::testing::Test
{
  protected:
    /**
    A sky of a turn, 1024 x 128: four bands of 256 columns (the indexes 10 to
    13, from +x counterclockwise) over the horizon (rows up to 100), and the index
    200 under it
    */
    static DoomPicture bands();

    /**
    The red of a texel of a face; the palette has a red of i for the index i
    */
    static int redOf(const DoomSkyFaces &faces, int face, int x, int y);
};

DoomPicture DoomSkyFacesTest::bands()
{
    java::ArrayList<unsigned char> indexes;
    java::ArrayList<unsigned char> opaque;
    for (int y = 0; y < 128; y++)
    {
        for (int x = 0; x < 1024; x++)
        {
            indexes.add(static_cast<unsigned char>(y < 100 ? 10 + x / 256 : 200));
            opaque.add(1);
        }
    }
    return DoomPicture(1024, 128, 0, 0, indexes, opaque);
}

int DoomSkyFacesTest::redOf(const DoomSkyFaces &faces, int face, int x, int y)
{
    RGBAPixel pixel;
    faces.getFace(face)->getPixelRgba(x, y, &pixel);
    EXPECT_EQ(255, static_cast<unsigned char>(pixel.a));
    return static_cast<unsigned char>(pixel.r);
}

TEST_F(DoomSkyFacesTest, EachSideShowsItsQuarterOfTheTurnOverTheHorizon)
{
    // Arrange
    RGBColorPalette palette;
    for (int i = 0; i < 256; i++)
    {
        palette.setColorAt(i, i / 255.0, 0.0, 0.0);
    }

    // Action
    const DoomSkyFaces faces(bands(), palette, 64);

    // Assert: over the horizon, just counterclockwise from +x is the band 0,
    // from +y the band 1, from -x the band 2 and from -y the band 3 (the
    // texel 31 is just at the left of the middle of a face, the texel 32 just
    // at its right); under it and on the face down, the last row
    EXPECT_EQ(10, redOf(faces, DoomSkyFaces::RIGHT, 31, 20));
    EXPECT_EQ(11, redOf(faces, DoomSkyFaces::FRONT, 31, 20));
    EXPECT_EQ(12, redOf(faces, DoomSkyFaces::LEFT, 31, 20));
    EXPECT_EQ(13, redOf(faces, DoomSkyFaces::BACK, 31, 20));
    EXPECT_EQ(13, redOf(faces, DoomSkyFaces::RIGHT, 32, 20));
    EXPECT_EQ(10, redOf(faces, DoomSkyFaces::FRONT, 32, 20));
    EXPECT_EQ(200, redOf(faces, DoomSkyFaces::FRONT, 32, 40));
    EXPECT_EQ(200, redOf(faces, DoomSkyFaces::DOWN, 10, 50));
}

TEST_F(DoomSkyFacesTest, AnEmptySkyGivesBlackFaces)
{
    // Arrange
    RGBColorPalette palette;

    // Action
    const DoomSkyFaces faces(DoomPicture(), palette, 8);

    // Assert
    EXPECT_EQ(0, redOf(faces, DoomSkyFaces::UP, 3, 3));
    EXPECT_EQ(8, faces.getFace(DoomSkyFaces::UP)->getXSize());
}
