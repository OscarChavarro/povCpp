#include <gtest/gtest.h>

#include "java/lang/Math.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/gui/KeyEvent.h"
#include "vsdk/toolkit/gui/MouseEvent.h"
#include "vsdk/toolkit/gui/music/InstrumentViewController.h"
#include "vsdk/toolkit/gui/music/InstrumentViewListener.h"
#include "vsdk/toolkit/gui/music/InstrumentViewPartKind.h"
#include "vsdk/toolkit/gui/music/pianoroll/PianoRollBox.h"
#include "vsdk/toolkit/gui/music/sampledsynthesis/SampledInstrumentView.h"
#include "vsdk/toolkit/media/music/synthesis/SampledEnvelope.h"
#include "vsdk/toolkit/media/music/synthesis/SampledInstrument.h"
#include "vsdk/toolkit/media/music/synthesis/SampledInstrumentMap.h"
#include "vsdk/toolkit/media/music/synthesis/SampledInstrumentPart.h"
#include "vsdk/toolkit/media/music/synthesis/SampledInstrumentSection.h"
#include "vsdk/toolkit/media/music/synthesis/SampledOscillation.h"
#include "vsdk/toolkit/media/music/synthesis/SampledRegion.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"
#include "vsdk/toolkit/render/gizmo/InputGizmo2DPainter.h"
#include "vsdk/toolkit/render/music/SampledInstrumentViewPainter.h"

/*
The tests of SampledInstrumentView, SampledInstrumentViewPainter, SampledVoiceMonitor and SampledEnvelopeCurve.
*/

namespace
{

class LastPicked : public InstrumentViewListener
{
  public:
    int instrument;
    SampledInstrumentPart part;

    LastPicked() : instrument(-1), part(SampledInstrumentPart::ofInstrument())
    {
    }

    void instrumentPartPicked(int inInstrument, int element) override
    {
        instrument = inInstrument;
        part = SampledInstrumentPart::ofNumber(element);
    }
};

class FixedMeasurer : public InputGizmo2DPainter::TextMeasurer
{
  public:
    int getTextWidth(const java::String &text, int fontSize) const override
    {
        return text.length() * fontSize / 2;
    }

    int getTextHeight(int fontSize) const override
    {
        return fontSize;
    }
};

/**
A second of a square wave of 100 samples at 22050 Hz, with the second half as its loop
*/
SampledRegion regionOf(double root, double low, double high, bool looped)
{
    java::ArrayList<short> samples;
    for (int i = 0; i < 22050; i++)
    {
        samples.add(static_cast<short>(i % 100 < 50 ? 16384 : -16384));
    }
    SampledRegion region(samples, 22050, root);
    region.setPitches(low, high);
    if (looped)
    {
        region.setLoop(11000.0, 22000.0, true);
    }
    const double levels[6] = {0.0, 6.0, 12.0, 96.0, 96.0, 96.0};
    const double speeds[6] = {960.0, 60.0, 60.0, 420.0, 1000.0, 1000.0};
    region.setEnvelope(SampledEnvelope(levels, speeds, looped));
    region.setTremolo(SampledOscillation(5.0, 0.25, 1.0));
    return region;
}

SampledInstrument *instrumentOf(bool looped, int regions)
{
    java::ArrayList<SampledRegion> list;
    for (int i = 0; i < regions; i++)
    {
        list.add(regionOf(48.0 + 24.0 * i, 36.0 + 24.0 * i, 59.0 + 24.0 * i, looped));
    }
    return new SampledInstrument("", list);
}

/**
The program 0 is a file of two regions, and the percussion has the keys from 27 to 38 but the 30
*/
SampledInstrumentMap mapOf()
{
    SampledInstrumentMap map;
    map.setProgramFile(0, "piano");
    map.setProgramFile(1, "piano");
    map.setProgramFile(2, "organ");
    for (int key = 27; key <= 38; key++)
    {
        map.setPercussionFile(key, key == 30 ? java::String("") : java::String("drum") + java::String::valueOf(key));
    }
    return map;
}

void fillView(SampledInstrumentView &view, double width, double height)
{
    view.addInstrument("piano", instrumentOf(true, 2));
    view.addInstrument("drum38", instrumentOf(false, 1));
    view.reshape(width, height);
}

MouseEvent mouseIn(const PianoRollBox &box)
{
    MouseEvent e;
    e.setX(static_cast<int>(java::Math::floor(box.getX() + 0.5 * box.getWidth())));
    e.setY(static_cast<int>(java::Math::floor(box.getY() + 0.8 * box.getHeight())));
    e.setButton(MouseEvent::BUTTON1);
    return e;
}

void click(InstrumentViewController &controller, const PianoRollBox &box)
{
    controller.processMousePressedEvent(mouseIn(box));
    controller.processMouseReleasedEvent(mouseIn(box));
}

KeyEvent keyOf(int keycode)
{
    KeyEvent e;
    e.keycode = keycode;
    return e;
}

} // namespace

TEST(SampledInstrumentViewTest, AsksForTheFilesThatItNeeds)
{
    // Arrange
    SampledInstrumentView view(mapOf(), ".pat", "The patches");
    fillView(view, 900.0, 700.0);

    // Action
    const int ofThePiano = static_cast<int>(view.getMissingFiles().size());
    view.select(2, SampledInstrumentPart::ofInstrument());
    const java::ArrayList<java::String> ofTheOrgan = view.getMissingFiles();
    const java::String reading = view.getMissingText();
    const bool silent = !view.hasSound(60);
    view.refuseFile("organ");
    const java::String refused = view.getMissingText();
    view.select(view.findInstrument("DRUM28"), SampledInstrumentPart::ofInstrument());
    const java::ArrayList<java::String> ofThePercussion = view.getMissingFiles();

    // Assert
    EXPECT_EQ(0, ofThePiano);
    ASSERT_EQ(1, static_cast<int>(ofTheOrgan.size()));
    EXPECT_STREQ("organ", ofTheOrgan.get(0).c_str());
    EXPECT_STREQ("Reading organ.pat...", reading.c_str());
    EXPECT_STREQ("organ.pat could not be read", refused.c_str());
    EXPECT_TRUE(silent);
    EXPECT_EQ(12, view.getPercussionCount());
    EXPECT_EQ(27, view.getFirstPercussionKey());
    EXPECT_EQ(129, view.getInstrumentIndex());
    ASSERT_EQ(10, static_cast<int>(ofThePercussion.size()));
    EXPECT_STREQ("drum28", ofThePercussion.get(0).c_str());
    EXPECT_STREQ("27  drum27", view.getInstrumentText(128).c_str());
    EXPECT_STREQ("30  -", view.getInstrumentText(131).c_str());
    EXPECT_STREQ("38  Acoustic Snare", view.getInstrumentText(139).c_str());
    EXPECT_TRUE(view.hasSound(38));
    EXPECT_FALSE(view.hasSound(28));
    EXPECT_EQ(-1, view.findInstrument("flute"));
}

TEST(SampledInstrumentViewTest, ShowsTheRegionOfTheKeyThatPlays)
{
    // Arrange
    SampledInstrumentView view(mapOf(), ".pat", "The patches");
    fillView(view, 900.0, 700.0);
    InstrumentViewController controller(view, nullptr);

    // Action: the Q plays the C4, the next region, and then the C3 of the first one
    controller.processKeyPressedEvent(keyOf(KeyEvent::KEY_q));
    const int high = view.getRegionIndex();
    const java::String sound = view.getLineText(SampledInstrumentView::SOUND, 0);
    controller.update(5.0);
    controller.update(5.1);
    const double loss = view.getMonitor().getLoss();
    const double position = view.getMonitor().getPosition();
    controller.processKeyReleasedEvent(keyOf(KeyEvent::KEY_q));
    controller.update(5.2);
    controller.update(5.4);
    const bool active = controller.isAnimated() && view.isMonitorActive();
    controller.processKeyPressedEvent(keyOf(KeyEvent::KEY_z));

    // Assert: the envelope reaches its start in a tenth of a second
    EXPECT_EQ(1, high);
    EXPECT_STREQ("C4 sounds C4, 261.6 Hz", sound.c_str());
    EXPECT_NEAR(0.0, loss, 1e-9);
    EXPECT_NEAR(1102.5, position, 1e-6);
    EXPECT_FALSE(active);
    EXPECT_EQ(0, view.getRegionIndex());
    EXPECT_STREQ("1.000 times the recording", view.getLineText(SampledInstrumentView::SOUND, 1).c_str());
    EXPECT_STREQ("C2 to B3", view.getLineText(SampledInstrumentView::SOUND, 2).c_str());
}

TEST(SampledInstrumentViewTest, ChoosesTheRegionsAndTheirParts)
{
    // Arrange
    SampledInstrumentView view(mapOf(), ".pat", "The patches");
    fillView(view, 900.0, 700.0);
    InstrumentViewController controller(view, nullptr);
    LastPicked picked;
    controller.setListener(&picked);

    // Action
    click(controller, view.getRegionBox(0));
    const SampledInstrumentPart region = picked.part;
    const int key = view.getShownKey();
    click(controller, view.getLoopBox());
    const SampledInstrumentPart loop = picked.part;
    click(controller, view.getLineBox(SampledInstrumentView::ENVELOPE, 3));
    const SampledInstrumentPart tremolo = picked.part;
    click(controller, view.getButtonBox(InstrumentViewPartKind::NEXT));

    // Assert
    EXPECT_TRUE(region.isSameAs(SampledInstrumentPart(SampledInstrumentSection::REGION, 0)));
    EXPECT_EQ(48, key);
    EXPECT_TRUE(loop.isSameAs(SampledInstrumentPart(SampledInstrumentSection::LOOP, 0)));
    EXPECT_TRUE(tremolo.isSameAs(SampledInstrumentPart(SampledInstrumentSection::TREMOLO, 0)));
    EXPECT_EQ(1, picked.instrument);
    EXPECT_STREQ("11000.0 to 22000.0, both ways", view.getLineText(SampledInstrumentView::RECORDING, 3).c_str());
    EXPECT_STREQ("0.0 dB in 100 ms", view.getLineText(SampledInstrumentView::ENVELOPE, 0).c_str());
    EXPECT_STREQ("at -12.0 dB from 300 ms", view.getLineText(SampledInstrumentView::ENVELOPE, 1).c_str());
    EXPECT_STREQ("silence in 200 ms", view.getLineText(SampledInstrumentView::ENVELOPE, 2).c_str());
    EXPECT_STREQ("5.0 Hz, 25 % of the loudness, whole in 1.00 s",
                 view.getLineText(SampledInstrumentView::ENVELOPE, 3).c_str());
    EXPECT_STREQ("none", view.getLineText(SampledInstrumentView::ENVELOPE, 4).c_str());
    EXPECT_STREQ("1  Bright Acoustic Piano: piano.pat, 2 sounds", view.getInstrumentTitle().c_str());
}

TEST(SampledInstrumentViewTest, APercussionWithoutALoopPlaysToItsEnd)
{
    // Arrange
    SampledInstrumentView view(mapOf(), ".pat", "The patches");
    fillView(view, 900.0, 700.0);
    view.select(139, SampledInstrumentPart::ofInstrument());

    // Action: the envelope goes by itself to the silence in 0.5 seconds
    view.pressKey(38);
    view.releaseKey(38);
    view.advanceMonitor(0.25);
    const double loss = view.getMonitor().getLoss();
    view.advanceMonitor(0.2);
    const bool before = view.isMonitorActive();
    view.advanceMonitor(0.2);

    // Assert
    EXPECT_NEAR(9.0, loss, 1e-9);
    EXPECT_TRUE(before);
    EXPECT_FALSE(view.isMonitorActive());
    EXPECT_STREQ("not heard: it plays to its end", view.getLineText(SampledInstrumentView::ENVELOPE, 2).c_str());
    EXPECT_STREQ("none: it is heard once", view.getLineText(SampledInstrumentView::RECORDING, 3).c_str());
}

TEST(SampledInstrumentViewTest, PaintsInsideTheSurface)
{
    const double widths[3] = {900.0, 420.0, 60.0};
    const double heights[3] = {700.0, 300.0, 40.0};
    const int instruments[3] = {0, 2, 139};
    for (int i = 0; i < 9; i++)
    {
        // Arrange
        const double width = widths[i / 3];
        const double height = heights[i / 3];
        SampledInstrumentView view(mapOf(), ".pat", "The patches");
        fillView(view, width, height);
        view.select(instruments[i % 3], SampledInstrumentPart(SampledInstrumentSection::LOOP, 0));
        view.reshape(width, height);
        if (view.hasSound(38))
        {
            view.pressKey(38);
            view.advanceMonitor(0.05);
        }

        // Action
        Gizmo2DDrawList list;
        SampledInstrumentViewPainter::paint(list, view, FixedMeasurer());

        // Assert
        const java::ArrayList<Gizmo2DDrawList::Primitive> primitives = list.getPrimitivesInDrawingOrder();
        EXPECT_GT(primitives.size(), 10);
        for (int j = 0; i < 3 && j < primitives.size(); j++)
        {
            const Gizmo2DDrawList::Primitive &p = primitives.get(j);
            for (int k = 0; k < p.getNumberOfVertices(); k++)
            {
                EXPECT_TRUE(p.getX(k) >= -0.001 && p.getX(k) <= width + 0.001);
                EXPECT_TRUE(p.getY(k) >= -0.001 && p.getY(k) <= height + 0.001);
            }
        }
    }
}
