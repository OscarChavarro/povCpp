#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/gui/media/MediaPlayerBar.h"
#include "vsdk/toolkit/render/MediaPlayerBarPainter.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"

/*
C++ counterpart of Java's `MediaPlayerBarPainterTest`, with a measurer of 10
pixels per character, in a surface of 800x600 pixels.
*/
namespace {

class FixedWidthMeasurer : public InputGizmo2DPainter::TextMeasurer {
public:
    FixedWidthMeasurer() {}

    int getTextWidth(const java::String& text, int) const override
    {
        return 10 * static_cast<int>(text.length());
    }

    int getTextHeight(int fontSize) const override
    {
        return fontSize;
    }
};

const FixedWidthMeasurer MEASURER;

/// The index of the last label with a text, the white one over its shadow; -1 for none
int labelOf(const java::ArrayList<Gizmo2DDrawList::Primitive>& primitives, const java::String& text)
{
    int found = -1;
    for ( int i = 0; i < primitives.size(); i++ ) {
        if ( primitives.get(i).getText().equals(text) ) {
            found = i;
        }
    }
    return found;
}

}

TEST(MediaPlayerBarPainterTest, theTextsAtTheRightTellTheTitleThePositionTheDurationAndTheState)
{
    MediaPlayerBar bar;
    bar.reshape(800, 600);
    bar.setTitle("DSPISTOL");
    bar.setDuration(1.1);
    bar.setPosition(0.25);
    bar.setState(MediaPlayerBar::PAUSED);
    Gizmo2DDrawList list;

    MediaPlayerBarPainter::paint(&list, bar, MEASURER);

    const java::String time = "0:00.25 / 0:01.10  paused";
    EXPECT_STREQ(MediaPlayerBarPainter::getTimeText(bar).c_str(), time.c_str());
    const java::ArrayList<Gizmo2DDrawList::Primitive> primitives = list.getPrimitivesInDrawingOrder();
    ASSERT_EQ(primitives.size(), 4);
    const int title = labelOf(primitives, "DSPISTOL");
    const int timeLabel = labelOf(primitives, time);
    ASSERT_EQ(title, 1);
    ASSERT_EQ(timeLabel, 3);
    const double left = bar.getPanelX() + bar.getPanelWidth() + MediaPlayerBarPainter::PADDING;
    const double middle = bar.getPanelY() + bar.getPanelHeight() / 2.0;
    EXPECT_DOUBLE_EQ(primitives.get(title).getX(0), left + 40.0);
    EXPECT_DOUBLE_EQ(primitives.get(title).getY(0), middle - MediaPlayerBarPainter::LINE_HEIGHT / 2.0);
    EXPECT_DOUBLE_EQ(primitives.get(timeLabel).getX(0), left + 10.0 * time.length() / 2.0);
    EXPECT_DOUBLE_EQ(primitives.get(timeLabel).getY(0), middle + MediaPlayerBarPainter::LINE_HEIGHT / 2.0);
    EXPECT_STREQ(primitives.get(0).getText().c_str(), "DSPISTOL");
    EXPECT_DOUBLE_EQ(primitives.get(0).getX(0),
        primitives.get(title).getX(0) + MediaPlayerBarPainter::SHADOW_OFFSET);
}

TEST(MediaPlayerBarPainterTest, withoutATitleOnlyTheTimeIsTold)
{
    MediaPlayerBar bar;
    Gizmo2DDrawList list;

    MediaPlayerBarPainter::paint(&list, bar, MEASURER);

    const java::ArrayList<Gizmo2DDrawList::Primitive> primitives = list.getPrimitivesInDrawingOrder();
    ASSERT_EQ(primitives.size(), 2);
    EXPECT_EQ(labelOf(primitives, "0:00.00 / 0:00.00  stopped"), 1);
    EXPECT_DOUBLE_EQ(primitives.get(1).getY(0), bar.getPanelY() + bar.getPanelHeight() / 2.0);
}
