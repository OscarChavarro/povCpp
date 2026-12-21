#include <gtest/gtest.h>

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/media/doom/DoomPatchPlacement.h"
#include "vsdk/toolkit/media/doom/DoomTextureComposition.h"
#include "vsdk/toolkit/media/doom/DoomTextureDefinition.h"
#include "vsdk/toolkit/media/doom/DoomTextureLumpTestTextures.h"
#include "vsdk/toolkit/render/doom/DoomTextureCompositionLayout.h"
#include "vsdk/toolkit/render/doom/DoomTextureCompositionPainter.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"

/*
C++ counterpart of Java's `DoomTextureCompositionPainterTest`: the tests of DoomTextureCompositionLayout and
DoomTextureCompositionPainter, with a measurer of 10 pixels per character.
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

const CharacterMeasurer MEASURER;

/**
DOOR, of 64 x 64, with a patch of 64 x 64 and another one of 32 x 32 that goes out of its left and bottom sides
*/
DoomTextureComposition twoPatches()
{
    java::ArrayList<DoomPatchPlacement> placements;
    placements.add(DoomPatchPlacement("WALL", 0, 0, 7));
    placements.add(DoomPatchPlacement("SIGN", -8, 48, 9));
    java::ArrayList<DoomPicture> pictures;
    pictures.add(DoomTextureLumpTestTextures::pictureOf(64, 64));
    pictures.add(DoomTextureLumpTestTextures::pictureOf(32, 32));
    return DoomTextureComposition("TEXTURE1", 3, DoomTextureDefinition("DOOR", 64, 64, placements), pictures);
}

/**
LITE, of 32 x 128, with a number of patches of 8 x 8
*/
DoomTextureComposition manyPatches(int count)
{
    java::ArrayList<DoomPatchPlacement> placements;
    java::ArrayList<DoomPicture> pictures;
    for ( int p = 0; p < count; p++ ) {
        placements.add(DoomPatchPlacement(java::String("LITE") + java::String::valueOf(p), 8 * (p % 4), 8 * (p / 4),
            p));
        pictures.add(DoomTextureLumpTestTextures::pictureOf(8, 8));
    }
    return DoomTextureComposition("TEXTURE1", 0, DoomTextureDefinition("LITE", 32, 128, placements), pictures);
}

void expectRectangle(int left, int top, int right, int bottom, const int r[4])
{
    EXPECT_EQ(left, r[0]);
    EXPECT_EQ(top, r[1]);
    EXPECT_EQ(right, r[2]);
    EXPECT_EQ(bottom, r[3]);
}

bool hasLabel(const Gizmo2DDrawList& list, const char* text)
{
    const java::ArrayList<Gizmo2DDrawList::Primitive> primitives = list.getPrimitivesInDrawingOrder();
    for ( int i = 0; i < primitives.size(); i++ ) {
        if ( primitives.get(i).getText().equals(text) ) {
            return true;
        }
    }
    return false;
}

}

TEST(DoomTextureCompositionPainterTest, TheLabelsTellTheTextureAndThePlaceOfEachPatch)
{
    // Action
    const DoomTextureComposition door = twoPatches();
    const java::ArrayList<java::String> labels = DoomTextureCompositionPainter::getLabels(door);
    const java::ArrayList<java::String> patch = DoomTextureCompositionPainter::getPatchLabels(door, 1);
    const java::ArrayList<java::String> tile = DoomTextureCompositionPainter::getTileLabels(door, 1, true);
    const java::ArrayList<java::String> number = DoomTextureCompositionPainter::getTileLabels(door, 1, false);

    // Assert
    EXPECT_STREQ("DOOR", labels.get(0).c_str());
    EXPECT_STREQ("64 x 64 pixels, 2 patches", labels.get(2).c_str());
    EXPECT_STREQ("TEXTURE1, texture[3]", labels.get(3).c_str());
    EXPECT_STREQ("patch[1]: SIGN", patch.get(0).c_str());
    EXPECT_STREQ("PNAMES[9] at (-8, 48)", patch.get(1).c_str());
    EXPECT_STREQ("32 x 32 pixels", patch.get(2).c_str());
    EXPECT_STREQ("1: SIGN", tile.get(0).c_str());
    EXPECT_STREQ("PNAMES[9] at (-8, 48)", tile.get(1).c_str());
    EXPECT_EQ(1, number.size());
    EXPECT_STREQ("1", number.get(0).c_str());
}

TEST(DoomTextureCompositionPainterTest, ThePatchesAreTakenApartAndFramedInsideTheTexture)
{
    // Action
    const DoomTextureComposition door = twoPatches();
    const DoomTextureCompositionLayout layout(door, 1200, 700, &MEASURER);
    const int scale = layout.getTextureScale();
    int texture[4];
    int wall[4];
    int sign[4];
    int wallFrame[4];
    int signFrame[4];
    layout.getTextureRectangle(texture);
    layout.getPatchRectangle(0, wall);
    layout.getPatchRectangle(1, sign);
    const bool hasWallFrame = layout.getPatchFrame(0, wallFrame);
    const bool hasSignFrame = layout.getPatchFrame(1, signFrame);

    // Assert: the pictures have whole factors, do not touch, and the frames are cut to the texture
    EXPECT_TRUE(layout.isDetailed());
    EXPECT_TRUE(layout.getPatchScale() >= 1.0 && layout.getPatchScale() <= scale);
    EXPECT_EQ(64 * scale, texture[2] - texture[0]);
    EXPECT_EQ(static_cast<int>(64 * layout.getPatchScale()), wall[2] - wall[0]);
    EXPECT_EQ(static_cast<int>(32 * layout.getPatchScale()), sign[3] - sign[1]);
    EXPECT_TRUE(wall[0] >= texture[2] || wall[1] >= texture[3]);
    EXPECT_TRUE(sign[0] >= wall[2] || sign[1] >= wall[3]);
    EXPECT_TRUE(java::Math::max(wall[2], sign[2]) <= 1200 - 24 - layout.getColumnWidth());
    EXPECT_TRUE(texture[0] >= 24 && texture[1] >= 24 && java::Math::max(wall[3], sign[3]) <= 700 - 24);
    ASSERT_TRUE(hasWallFrame);
    ASSERT_TRUE(hasSignFrame);
    expectRectangle(texture[0], texture[1], texture[2], texture[3], wallFrame);
    expectRectangle(texture[0], texture[1] + 48 * scale, texture[0] + 24 * scale, texture[3], signFrame);
}

TEST(DoomTextureCompositionPainterTest, ManyPatchesHaveOnlyTheirNumbersWhenTheirLinesDoNotFit)
{
    // Arrange: in the small viewport the lines of the patches do not fit
    const DoomTextureComposition composition = manyPatches(64);

    // Action
    const DoomTextureCompositionLayout large(composition, 3000, 1400, &MEASURER);
    const DoomTextureCompositionLayout small(composition, 900, 700, &MEASURER);

    // Assert
    EXPECT_TRUE(large.isDetailed());
    EXPECT_FALSE(small.isDetailed());
    for ( int p = 0; p < 64; p++ ) {
        int tile[4];
        small.getPatchRectangle(p, tile);
        EXPECT_TRUE(tile[2] <= 900 - 24 - small.getColumnWidth() && tile[3] <= 700 - 24);
    }
}

TEST(DoomTextureCompositionPainterTest, TheSelectedPatchHasItsLinesInTheColumnAndAMissingOneSaysSo)
{
    // Arrange
    java::ArrayList<DoomPatchPlacement> placements;
    placements.add(DoomPatchPlacement("GONE", 0, 0, 2));
    java::ArrayList<DoomPicture> pictures;
    pictures.add(DoomPicture());
    const DoomTextureComposition gone("TEXTURE2", 0, DoomTextureDefinition("LOST", 64, 64, placements), pictures);
    const DoomTextureCompositionLayout layout(gone, 1200, 700, &MEASURER);
    Gizmo2DDrawList selected;
    Gizmo2DDrawList whole;

    // Action
    DoomTextureCompositionPainter::paint(&selected, gone, layout, 0, 1200, &MEASURER);
    DoomTextureCompositionPainter::paint(&whole, gone, layout, -1, 1200, &MEASURER);

    // Assert
    int frame[4];
    EXPECT_FALSE(layout.getPatchFrame(0, frame));
    EXPECT_TRUE(hasLabel(selected, "patch[0]: GONE"));
    EXPECT_TRUE(hasLabel(selected, "not in the WAD"));
    EXPECT_FALSE(hasLabel(whole, "patch[0]: GONE"));
    EXPECT_TRUE(hasLabel(whole, "0: GONE"));
    EXPECT_TRUE(hasLabel(whole, "64 x 64 pixels, 1 patch"));
}
