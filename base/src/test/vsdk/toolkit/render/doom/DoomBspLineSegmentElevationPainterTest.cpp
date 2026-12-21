#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/doom/DoomBspLeafTestFixtures.h"
#include "vsdk/toolkit/environment/scene/doom/DoomBspLineSegmentElevation.h"
#include "vsdk/toolkit/media/RGBColorPalette.h"
#include "vsdk/toolkit/media/doom/DoomMapMedia.h"
#include "vsdk/toolkit/render/doom/DoomBspLineSegmentElevationPainter.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"

/*
C++ counterpart of Java's `DoomBspLineSegmentElevationPainterTest`: the seg 0
of DoomBspLeafTestFixtures::splitLines, the right half of the top line of the
room, over the wall of its side in a viewport of 1000 x 800 pixels: the side
is 128 x 128 map units, 300 pixels wide (0.3 of the viewport), so a map unit
is 300 / 128 pixels and the frame goes from 676 to 976 and from 56 to 356.
*/
namespace {

const double EPS = 1.0e-6;

class FixedWidthMeasurer : public InputGizmo2DPainter::TextMeasurer {
public:
    FixedWidthMeasurer() {}

    virtual int getTextWidth(const java::String& text, int /*fontSize*/) const override
    {
        return 10 * static_cast<int>(text.length());
    }

    virtual int getTextHeight(int fontSize) const override
    {
        return fontSize;
    }
};

/**
Images without textures or flats: the walls of the room have none
*/
DoomMapMedia* media()
{
    java::ArrayList<unsigned char> indexes;
    indexes.add(0);
    return new DoomMapMedia(new RGBColorPalette(), java::ArrayList<java::String>(),
                            java::ArrayList<DoomPicture>(), java::ArrayList<java::String>(),
                            java::ArrayList<DoomPicture>(), DoomPicture(1, 1, 0, 0, indexes, indexes));
}

}

TEST(DoomBspLineSegmentElevationPainterTest, given_lineSegment_when_spanPlaced_then_itsPartOfTheFrameOfItsSide)
{
    // Arrange
    DoomMapMedia* images = media();
    const DoomBspLineSegmentElevation elevation(DoomBspLeafTestFixtures::splitLines(), *images, 0);

    // Action
    double span[4];
    DoomBspLineSegmentElevationPainter::calculateSpanRectangle(elevation, 1000, 800, span);

    // Assert
    EXPECT_NEAR(span[0], 826.0, EPS);
    EXPECT_NEAR(span[1], 56.0, EPS);
    EXPECT_NEAR(span[2], 976.0, EPS);
    EXPECT_NEAR(span[3], 356.0, EPS);
    delete images;
}

TEST(DoomBspLineSegmentElevationPainterTest, given_lineSegment_when_spanPainted_then_veilCutFrameAndName)
{
    // Arrange
    DoomMapMedia* images = media();
    const DoomBspLineSegmentElevation elevation(DoomBspLeafTestFixtures::splitLines(), *images, 0);
    const FixedWidthMeasurer measurer;
    Gizmo2DDrawList list;

    // Action
    DoomBspLineSegmentElevationPainter::paintSpan(&list, elevation, 1000, 800, &measurer);

    // Assert: the veil over the left half (the right one is the seg), the cut of the node, the four sides of the
    // frame and the name under it
    const java::ArrayList<Gizmo2DDrawList::Primitive> primitives = list.getPrimitivesInDrawingOrder();
    ASSERT_EQ(primitives.size(), 7);
    EXPECT_EQ(primitives.get(0).getKind(), Gizmo2DDrawList::Kind::POLYGON);
    EXPECT_NEAR(primitives.get(0).getX(0), 676.0, EPS);
    EXPECT_NEAR(primitives.get(0).getX(1), 826.0, EPS);
    EXPECT_NEAR(primitives.get(0).getOpacity(), DoomBspLineSegmentElevationPainter::VEIL_OPACITY, EPS);
    EXPECT_EQ(primitives.get(1).getKind(), Gizmo2DDrawList::Kind::LINE);
    EXPECT_NEAR(primitives.get(1).getX(0), 826.0, EPS);
    EXPECT_NEAR(primitives.get(1).getColor().getR(), 0.0, EPS);
    EXPECT_NEAR(primitives.get(2).getColor().getR(), 1.0, EPS);
    EXPECT_STREQ(primitives.get(6).getText().c_str(), "seg[0]  offset 64, length 64");
    EXPECT_NEAR(primitives.get(6).getY(0), 356.0 + 8.0 + 10.0, EPS);
    delete images;
}
