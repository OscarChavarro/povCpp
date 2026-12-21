#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/media/doom/DoomTextureDefinition.h"

/**
The tests of DoomTextureDefinition, with their helpers.
*/
class DoomTextureDefinitionTest : public ::testing::Test
{
  protected:
    /**
    A picture of the size whose texels all have the index, but the transparent one at (hole, hole)
    */
    static DoomPicture filled(int size, int index, int hole);
};

DoomPicture DoomTextureDefinitionTest::filled(int size, int index, int hole)
{
    java::ArrayList<unsigned char> indexes;
    java::ArrayList<unsigned char> opaque;
    for (int y = 0; y < size; y++)
    {
        for (int x = 0; x < size; x++)
        {
            indexes.add(static_cast<unsigned char>(index));
            opaque.add(x == hole && y == hole ? 0 : 1);
        }
    }
    return DoomPicture(size, size, 0, 0, indexes, opaque);
}

TEST_F(DoomTextureDefinitionTest, ComposesItsPatchesInOrderCutToTheTexture)
{
    // Arrange: a texture of 4 x 3 with a patch of 2 x 2 (index 1) half outside
    // on the left and one of 2 x 2 (index 2, its top left texel transparent)
    // at (1, 1), drawn after it
    java::ArrayList<DoomPatchPlacement> patches;
    patches.add(DoomPatchPlacement("ONE", -1, 0));
    patches.add(DoomPatchPlacement("TWO", 0, 1));
    const DoomTextureDefinition definition("WALL", 4, 3, patches);
    java::ArrayList<DoomPicture> pictures;
    pictures.add(filled(2, 1, -1));
    pictures.add(filled(2, 2, 0));

    // Action
    const DoomPicture texture = definition.compose(pictures);

    // Assert: the texel (0, 1) keeps the first patch under the hole of the second one
    EXPECT_EQ(4, texture.getWidth());
    EXPECT_EQ(3, texture.getHeight());
    EXPECT_EQ(1, texture.getIndex(0, 0));
    EXPECT_EQ(1, texture.getIndex(0, 1));
    EXPECT_EQ(2, texture.getIndex(1, 1));
    EXPECT_EQ(2, texture.getIndex(0, 2));
    EXPECT_EQ(2, texture.getIndex(1, 2));
    EXPECT_FALSE(texture.isOpaque(1, 0));
    EXPECT_FALSE(texture.isOpaque(3, 2));
    EXPECT_TRUE(texture.hasTransparency());
}

TEST_F(DoomTextureDefinitionTest, AMissingPatchLeavesItsTexelsTransparent)
{
    // Arrange
    java::ArrayList<DoomPatchPlacement> patches;
    patches.add(DoomPatchPlacement("GONE", 0, 0));
    const DoomTextureDefinition definition("WALL", 2, 2, patches);
    java::ArrayList<DoomPicture> pictures;
    pictures.add(DoomPicture());

    // Action
    const DoomPicture texture = definition.compose(pictures);

    // Assert
    EXPECT_FALSE(texture.isOpaque(0, 0));
    EXPECT_FALSE(texture.isOpaque(1, 1));
}
