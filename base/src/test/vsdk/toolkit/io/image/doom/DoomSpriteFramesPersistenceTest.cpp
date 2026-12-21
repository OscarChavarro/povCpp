#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/geometry/doom/wad/WadArchivePersistence.h"
#include "vsdk/toolkit/io/image/doom/DoomSpriteFramesPersistence.h"
#include "vsdk/toolkit/io/geometry/doom/wad/DoomTestWads.h"

/**
The tests of DoomSpriteFramesPersistence, with their helpers.
*/
class DoomSpriteFramesPersistenceTest : public ::testing::Test
{
  protected:
    /**
    The frames of the sprites of a WAD file of the tests, or null when the file is not there
    */
    static DoomSpriteFrames *importFrames(const char *fileName, const java::ArrayList<java::String> &sprites);
};

DoomSpriteFrames *DoomSpriteFramesPersistenceTest::importFrames(const char *fileName,
                                                                 const java::ArrayList<java::String> &sprites)
{
    const java::String path = DoomTestWads::pathOf(fileName);
    FilePersistenceElement *in = FilePersistenceElement::open(path.c_str(), FilePersistenceElement::OPEN_READ);
    if (in == nullptr)
    {
        return nullptr;
    }
    const WadDirectory directory = WadArchivePersistence::importDirectory(*in);
    DoomSpriteFrames *frames = DoomSpriteFramesPersistence::importSpriteFrames(*in, directory, sprites);
    in->close();
    delete in;
    return frames;
}

TEST_F(DoomSpriteFramesPersistenceTest, ReadsTheFramesOfTheSpritesOfTheWeapons)
{
    // Arrange
    java::ArrayList<java::String> sprites;
    sprites.add(java::String("PISG"));
    sprites.add(java::String("PISF"));
    sprites.add(java::String("SHT2"));

    // Action
    DoomSpriteFrames *frames = importFrames("doom.wad", sprites);
    if (frames == nullptr)
    {
        GTEST_SKIP() << DoomTestWads::notFound("doom.wad").c_str();
    }

    // Assert: the 5 frames of the pistol and its flash, and no super shotgun in Doom; found without case; the
    // weapons hang under their position (a negative top offset)
    EXPECT_EQ(6, frames->getCount());
    const int ready = frames->find(java::String("pisga0"));
    ASSERT_GE(ready, 0);
    EXPECT_FALSE(frames->getPicture(ready).isEmpty());
    EXPECT_LT(frames->getPicture(ready).getTopOffset(), 0);
    EXPECT_GE(frames->find(java::String("PISFA0")), 0);
    EXPECT_LT(frames->find(java::String("SHT2A0")), 0);
    delete frames;
}
