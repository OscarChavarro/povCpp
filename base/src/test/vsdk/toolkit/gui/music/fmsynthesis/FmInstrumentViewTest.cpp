#include <gtest/gtest.h>

#include "java/lang/Math.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/gui/KeyEvent.h"
#include "vsdk/toolkit/gui/MouseEvent.h"
#include "vsdk/toolkit/gui/music/InstrumentViewController.h"
#include "vsdk/toolkit/gui/music/InstrumentViewListener.h"
#include "vsdk/toolkit/gui/music/InstrumentViewPartKind.h"
#include "vsdk/toolkit/gui/music/PianoKeyboard.h"
#include "vsdk/toolkit/gui/music/PianoTypingKeys.h"
#include "vsdk/toolkit/gui/music/fmsynthesis/FmInstrumentView.h"
#include "vsdk/toolkit/gui/music/pianoroll/PianoRollBox.h"
#include "vsdk/toolkit/media/music/GeneralMidi.h"
#include "vsdk/toolkit/media/music/MidiEvent.h"
#include "vsdk/toolkit/media/music/MidiLiveEngine.h"
#include "vsdk/toolkit/media/music/synthesis/FmInstrument.h"
#include "vsdk/toolkit/media/music/synthesis/FmInstrumentBank.h"
#include "vsdk/toolkit/media/music/synthesis/FmInstrumentPart.h"
#include "vsdk/toolkit/media/music/synthesis/FmInstrumentSection.h"
#include "vsdk/toolkit/media/music/synthesis/FmVoice.h"
#include "vsdk/toolkit/media/music/synthesis/FmVoiceMonitor.h"
#include "vsdk/toolkit/media/music/synthesis/OplRegisters.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"
#include "vsdk/toolkit/render/gizmo/InputGizmo2DPainter.h"
#include "vsdk/toolkit/render/music/FmInstrumentViewPainter.h"

/*
The tests of FmInstrumentView, InstrumentViewController, FmInstrumentViewPainter, PianoKeyboard and PianoTypingKeys.
*/

namespace
{

class ListeningEngine : public MidiLiveEngine
{
  public:
    java::ArrayList<java::String> heard;
    double sample;

    ListeningEngine() : sample(0.0)
    {
    }

    void processEvent(const MidiEvent &event) override
    {
        heard.add(event.describe());
    }

    void stop() override
    {
        heard.add("stop");
    }

    void readWave(double *samples, int count) override
    {
        for (int i = 0; i < count; i++)
        {
            samples[i] = sample * java::Math::sin(2.0 * java::Math::PI * (i + 25) / 100.0);
        }
    }

    int getSampleRate() const override
    {
        return 44100;
    }
};

class LastPicked : public InstrumentViewListener
{
  public:
    int instrument;
    FmInstrumentPart part;

    LastPicked() : instrument(-1), part(FmInstrumentPart::ofInstrument())
    {
    }

    void instrumentPartPicked(int inInstrument, int element) override
    {
        instrument = inInstrument;
        part = FmInstrumentPart::ofNumber(element);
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
The programs have one voice, and the percussion two ones
*/
FmInstrumentBank bankOf()
{
    const FmVoice voice = OplRegisters::voiceOf(OplRegisters::operatorOf(0x22, 0x10, 0xF0, 0x0F, 0),
                                                OplRegisters::operatorOf(0x21, 0x00, 0xF0, 0x0F, 1), 0x06, 12);
    java::ArrayList<FmInstrument> programs;
    for (int i = 0; i < GeneralMidi::PROGRAMS; i++)
    {
        programs.add(FmInstrument(java::String("program ") + java::String::valueOf(i), FmInstrument::NO_FIXED_KEY,
                                  voice, voice, false, 0.0));
    }
    java::ArrayList<FmInstrument> percussions;
    for (int i = 0; i < 47; i++)
    {
        percussions.add(
            FmInstrument(java::String("percussion ") + java::String::valueOf(i), 60, voice, voice, true, 0.25));
    }
    return FmInstrumentBank(programs, percussions, 35);
}

MouseEvent mouseAt(double x, double y)
{
    MouseEvent e;
    e.setX(static_cast<int>(java::Math::floor(x)));
    e.setY(static_cast<int>(java::Math::floor(y)));
    e.setButton(MouseEvent::BUTTON1);
    return e;
}

MouseEvent mouseIn(const PianoRollBox &box)
{
    return mouseAt(box.getX() + 0.5 * box.getWidth(), box.getY() + 0.8 * box.getHeight());
}

KeyEvent keyOf(int keycode)
{
    KeyEvent e;
    e.keycode = keycode;
    return e;
}

void click(InstrumentViewController &controller, const PianoRollBox &box)
{
    controller.processMousePressedEvent(mouseIn(box));
    controller.processMouseReleasedEvent(mouseIn(box));
}

} // namespace

TEST(FmInstrumentViewTest, FindsTheKeysOfThePiano)
{
    // Arrange: room for every octave, and for two ones
    const PianoKeyboard whole(PianoRollBox(0.0, 100.0, 1000.0, 80.0), 60);
    const PianoKeyboard cut(PianoRollBox(0.0, 100.0, 220.0, 80.0), 60);

    // Assert
    EXPECT_EQ(24, whole.getFirstKey());
    EXPECT_EQ(108, whole.getLastKey());
    EXPECT_EQ(60, cut.getFirstKey());
    EXPECT_EQ(84, cut.getLastKey());
    for (int key = 24; key <= 108; key++)
    {
        const PianoRollBox box = whole.getKeyBox(key);
        EXPECT_EQ(key, whole.findKey(box.getX() + 0.5 * box.getWidth(), box.getBottom() - 1.0));
    }
    EXPECT_EQ(-1, whole.findKey(500.0, 99.0));
    EXPECT_EQ(0, PianoTypingKeys::findSemitone(keyOf(KeyEvent::KEY_z)));
    EXPECT_EQ(13, PianoTypingKeys::findSemitone(keyOf(KeyEvent::KEY_2)));
    EXPECT_EQ(28, PianoTypingKeys::findSemitone(keyOf(KeyEvent::KEY_P)));
    EXPECT_EQ(12, PianoTypingKeys::findSemitone(keyOf(KeyEvent::KEY_COMMA)));
    EXPECT_EQ(-1, PianoTypingKeys::findSemitone(keyOf(KeyEvent::KEY_ESC)));
    EXPECT_STREQ("M", PianoTypingKeys::getLetter(11).c_str());
    EXPECT_STREQ("Q", PianoTypingKeys::getLetter(12).c_str());
}

TEST(FmInstrumentViewTest, PlaysWithThePointerAndWithTheKeyboard)
{
    // Arrange
    const FmInstrumentBank bank = bankOf();
    FmInstrumentView view(bank, "GENMIDI");
    view.reshape(900.0, 700.0);
    ListeningEngine engine;
    InstrumentViewController controller(view, &engine);
    const PianoKeyboard keyboard = view.getKeyboard();

    // Action: the pointer goes from C4 to D4, and the keyboard plays a C3 that repeats
    controller.processMousePressedEvent(mouseIn(keyboard.getKeyBox(60)));
    controller.processMouseDraggedEvent(mouseIn(keyboard.getKeyBox(62)));
    const bool sounding = view.isSounding(62) && !view.isSounding(60);
    controller.processMouseReleasedEvent(mouseIn(keyboard.getKeyBox(62)));
    controller.processKeyPressedEvent(keyOf(KeyEvent::KEY_z));
    controller.processKeyPressedEvent(keyOf(KeyEvent::KEY_z));
    controller.processKeyPressedEvent(keyOf(KeyEvent::KEY_RIGHT));
    controller.processKeyReleasedEvent(keyOf(KeyEvent::KEY_Z));
    controller.processKeyPressedEvent(keyOf(KeyEvent::KEY_x));
    const bool released = controller.releaseKeys();

    // Assert
    const int count = 12;
    const char *const expected[count] = {"program 0 Acoustic Grand Piano", "note on C4, velocity 110", "note off C4",
                                         "program 0 Acoustic Grand Piano", "note on D4, velocity 110", "note off D4",
                                         "program 0 Acoustic Grand Piano", "note on C3, velocity 110", "note off C3",
                                         "program 0 Acoustic Grand Piano", "note on D4, velocity 110", "note off D4"};
    EXPECT_TRUE(sounding);
    EXPECT_TRUE(released);
    ASSERT_EQ(count, static_cast<int>(engine.heard.size()));
    for (int i = 0; i < count; i++)
    {
        EXPECT_TRUE(engine.heard.get(i).startsWith((java::String("channel 1: ") + expected[i]).c_str()));
    }
}

TEST(FmInstrumentViewTest, PlaysThePercussionAndShowsItsInstrument)
{
    // Arrange
    const FmInstrumentBank bank = bankOf();
    FmInstrumentView view(bank, "GENMIDI");
    view.reshape(900.0, 700.0);
    ListeningEngine engine;
    InstrumentViewController controller(view, &engine);
    LastPicked picked;
    controller.setListener(&picked);

    // Action: the keys out of the percussion do not sound
    click(controller, view.getButtonBox(InstrumentViewPartKind::PERCUSSIONS));
    const int first = picked.instrument;
    controller.processMousePressedEvent(mouseIn(view.getKeyboard().getKeyBox(38)));
    controller.processMouseReleasedEvent(mouseIn(view.getKeyboard().getKeyBox(38)));
    controller.processMousePressedEvent(mouseIn(view.getKeyboard().getKeyBox(100)));

    // Assert: what is played is seen, and it is not a choice of the user
    EXPECT_EQ(128, first);
    EXPECT_EQ(128, picked.instrument);
    EXPECT_EQ(131, view.getInstrumentIndex());
    EXPECT_EQ(38, view.getPercussionKey());
    ASSERT_EQ(2, static_cast<int>(engine.heard.size()));
    EXPECT_TRUE(engine.heard.get(0).startsWith("channel 10: "));
    EXPECT_STREQ("38  percussion 3", view.getInstrumentText(131).c_str());
}

TEST(FmInstrumentViewTest, ChoosesInstrumentsAndTheirParts)
{
    // Arrange
    const FmInstrumentBank bank = bankOf();
    FmInstrumentView view(bank, "GENMIDI");
    view.reshape(900.0, 700.0);
    InstrumentViewController controller(view, nullptr);
    LastPicked picked;
    controller.setListener(&picked);

    // Action
    controller.processKeyPressedEvent(keyOf(KeyEvent::KEY_UP));
    const int beforeTheFirst = picked.instrument;
    click(controller, view.getRowBox(3));
    const int inTheList = picked.instrument;
    controller.processKeyPressedEvent(keyOf(KeyEvent::KEY_DOWN));
    const int next = picked.instrument;
    click(controller, view.getFieldBox(FmInstrumentSection::CARRIER, FmInstrumentPart::WAVEFORM));
    const FmInstrumentPart waveform = picked.part;
    click(controller, view.getKeyOffsetBox());
    const FmInstrumentPart offset = picked.part;
    click(controller, view.getFeedbackBox());
    const FmInstrumentPart feedback = picked.part;
    click(controller, view.getTabBox(1));
    click(controller, view.getWaveBox(FmInstrumentSection::MODULATOR));

    // Assert
    EXPECT_EQ(-1, beforeTheFirst);
    EXPECT_EQ(3, inTheList);
    EXPECT_EQ(4, next);
    EXPECT_TRUE(waveform.isSameAs(FmInstrumentPart(FmInstrumentSection::CARRIER, 0, FmInstrumentPart::WAVEFORM)));
    EXPECT_TRUE(offset.isSection(FmInstrumentSection::KEY_OFFSET, 0));
    EXPECT_TRUE(feedback.isSection(FmInstrumentSection::FEEDBACK, 0));
    EXPECT_TRUE(picked.part.isSection(FmInstrumentSection::MODULATOR, 1));
    EXPECT_FALSE(view.isVoicePlayed());
    EXPECT_STREQ("half sine", view.getFieldText(FmInstrumentSection::CARRIER, FmInstrumentPart::WAVEFORM).c_str());
    EXPECT_STREQ("C4 sounds C5, 523 Hz", view.getSoundText(0).c_str());
    EXPECT_STREQ("Key +12 semitones", view.getSoundText(1).c_str());
}

TEST(FmInstrumentViewTest, ScrollsTheListToTheInstrumentShown)
{
    // Arrange
    const FmInstrumentBank bank = bankOf();
    FmInstrumentView view(bank, "GENMIDI");
    view.reshape(900.0, 700.0);
    InstrumentViewController controller(view, nullptr);

    // Action
    view.select(100, FmInstrumentPart::ofInstrument());
    view.reshape(900.0, 700.0);
    const int revealed = view.getFirstRow();
    MouseEvent wheel = mouseAt(20.0, 100.0);
    wheel.setClicks(-200);
    controller.processMouseWheelEvent(wheel);
    const int top = view.getFirstRow();
    view.reshape(900.0, 700.0);
    const PianoRollBox scroll = view.getListScrollBox();
    controller.processMousePressedEvent(mouseAt(scroll.getX() + 2.0, scroll.getBottom() - 1.0));

    // Assert: the wheel takes the list from the instrument shown, which it does not go back to
    EXPECT_TRUE(revealed < 100 && revealed > 80);
    EXPECT_EQ(0, top);
    EXPECT_EQ(128 - 17, view.getFirstRow());
    EXPECT_TRUE(view.getFirstRow() <= 128);
}

TEST(FmInstrumentViewTest, GoesOnWhileTheNoteIsHeard)
{
    // Arrange
    const FmInstrumentBank bank = bankOf();
    FmInstrumentView view(bank, "GENMIDI");
    view.reshape(900.0, 700.0);
    ListeningEngine engine;
    InstrumentViewController controller(view, &engine);
    controller.update(10.0);
    const bool still = controller.isAnimated();

    // Action
    controller.processKeyPressedEvent(keyOf(KeyEvent::KEY_q));
    engine.sample = 0.3;
    controller.update(20.0);
    controller.update(20.1);
    const double carrierLoss = view.getMonitor().getCarrierLoss();
    const int firstSample = view.getFirstShownSample();
    controller.processKeyReleasedEvent(keyOf(KeyEvent::KEY_q));
    engine.sample = 0.0;
    for (int i = 0; i < 30; i++)
    {
        controller.update(20.2 + 0.1 * i);
    }

    // Assert: the clock of the note starts with it, and the wave is drawn from a crossing of zero
    EXPECT_FALSE(still);
    EXPECT_NEAR(0.0, carrierLoss, 1.0e-9);
    EXPECT_NEAR(0.1, view.getMonitor().getPressedSeconds(), 0.02);
    EXPECT_NEAR(75.5, firstSample % 100, 0.6);
    EXPECT_FALSE(controller.isAnimated());
}

TEST(FmInstrumentViewTest, PaintsInsideTheSurface)
{
    const double widths[3] = {900.0, 420.0, 60.0};
    const double heights[3] = {700.0, 300.0, 40.0};
    for (int i = 0; i < 3; i++)
    {
        // Arrange
        const FmInstrumentBank bank = bankOf();
        FmInstrumentView view(bank, "GENMIDI");
        view.reshape(widths[i], heights[i]);
        view.select(130, FmInstrumentPart(FmInstrumentSection::MODULATOR, 1, FmInstrumentPart::LEVEL));
        view.reshape(widths[i], heights[i]);
        view.pressKey(40);
        view.getMonitor().advance(0.05);

        // Action
        Gizmo2DDrawList list;
        FmInstrumentViewPainter::paint(list, view, FixedMeasurer());

        // Assert
        EXPECT_GT(list.getPrimitivesInDrawingOrder().size(), 10);
        const java::ArrayList<Gizmo2DDrawList::Primitive> primitives = list.getPrimitivesInDrawingOrder();
        for (int j = 0; j < static_cast<int>(primitives.size()); j++)
        {
            const Gizmo2DDrawList::Primitive &p = primitives.get(j);
            for (int k = 0; i == 0 && k < p.getNumberOfVertices(); k++)
            {
                EXPECT_TRUE(p.getX(k) >= -0.001 && p.getX(k) <= widths[i] + 0.001);
                EXPECT_TRUE(p.getY(k) >= -0.001 && p.getY(k) <= heights[i] + 0.001);
            }
        }
    }
}
