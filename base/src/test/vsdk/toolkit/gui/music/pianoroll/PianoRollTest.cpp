#include <gtest/gtest.h>

#include "java/lang/Math.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/gui/MouseEvent.h"
#include "vsdk/toolkit/gui/music/pianoroll/MidiPianoRollTracks.h"
#include "vsdk/toolkit/gui/music/pianoroll/PianoRoll.h"
#include "vsdk/toolkit/gui/music/pianoroll/PianoRollBox.h"
#include "vsdk/toolkit/gui/music/pianoroll/PianoRollController.h"
#include "vsdk/toolkit/gui/music/pianoroll/PianoRollListener.h"
#include "vsdk/toolkit/gui/music/pianoroll/PianoRollPart.h"
#include "vsdk/toolkit/gui/music/pianoroll/PianoRollTrack.h"
#include "vsdk/toolkit/media/music/FakeSoundDevice.h"
#include "vsdk/toolkit/media/music/MidiDeviceOutput.h"
#include "vsdk/toolkit/media/music/MidiEvent.h"
#include "vsdk/toolkit/media/music/MidiPlayer.h"
#include "vsdk/toolkit/media/music/MidiPlayerState.h"
#include "vsdk/toolkit/media/music/MidiSequence.h"
#include "vsdk/toolkit/media/music/MidiSynthesizer.h"
#include "vsdk/toolkit/media/music/MidiTrack.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"
#include "vsdk/toolkit/render/gizmo/InputGizmo2DPainter.h"
#include "vsdk/toolkit/render/music/PianoRollPainter.h"

namespace
{

class SilentSynthesizer : public MidiSynthesizer
{
  public:
    void reset(int) override
    {
    }

    void processEvent(const MidiEvent &) override
    {
    }

    void setChannelAudible(int, bool) override
    {
    }

    void render(short *, int, int) override
    {
    }
};

class LastPicked : public PianoRollListener
{
  public:
    int event;
    int requests;

    LastPicked() : event(-1), requests(0)
    {
    }

    void eventPicked(int inEvent) override
    {
        event = inEvent;
    }

    void outputsRequested() override
    {
        requests++;
    }
};

class WideText : public InputGizmo2DPainter::TextMeasurer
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
At 100 ticks in a second, 20 seconds: a guitar in the channel 1 with a volume that changes, and a drum in the 10
*/
MidiSequence sequence()
{
    MidiTrack track;
    track.addEvent(MidiEvent::ofChannel(0, MidiEventCommand::PROGRAM_CHANGE, 0, 30, 0));
    track.addEvent(MidiEvent::ofController(100, 0, MidiEventController::VOLUME, 90));
    track.addEvent(MidiEvent::ofChannel(200, MidiEventCommand::NOTE_ON, 0, 60, 100));
    track.addEvent(MidiEvent::ofChannel(300, MidiEventCommand::NOTE_OFF, 0, 60, 0));
    track.addEvent(MidiEvent::ofChannel(400, MidiEventCommand::NOTE_ON, 9, 38, 100));
    track.addEvent(MidiEvent::ofChannel(2000, MidiEventCommand::NOTE_OFF, 9, 38, 0));
    java::ArrayList<MidiTrack> tracks;
    tracks.add(track);
    return MidiSequence(MidiSequence::ONE_TRACK, 50, tracks);
}

PianoRoll rollOf(double width)
{
    PianoRoll roll(MidiPianoRollTracks::tracksOf(sequence()), 20.0, "D_TEST", 0.0);
    roll.reshape(width, 600.0);
    return roll;
}

MouseEvent mouseAt(double x, double y)
{
    MouseEvent e;
    e.setX(static_cast<int>(java::Math::round(x)));
    e.setY(static_cast<int>(java::Math::round(y)));
    e.setButton(MouseEvent::BUTTON1);
    return e;
}

void click(PianoRollController &controller, double x, double y)
{
    controller.processMousePressedEvent(mouseAt(x, y));
    controller.processMouseReleasedEvent(mouseAt(x, y));
}

void clickOn(PianoRollController &controller, PianoRollPartKind kind, int track)
{
    const PianoRollBox box = controller.getRoll().getBox(kind, track);
    click(controller, box.getX() + 0.5 * box.getWidth(), box.getY() + 0.5 * box.getHeight());
}

void expectPaintsInside(const PianoRoll &roll)
{
    Gizmo2DDrawList list;
    PianoRollPainter::paint(list, roll, WideText());
    bool inside = true;
    int polygons = 0;
    const java::ArrayList<Gizmo2DDrawList::Primitive> primitives = list.getPrimitivesInDrawingOrder();
    for (int i = 0; i < primitives.size(); i++)
    {
        const Gizmo2DDrawList::Primitive &primitive = primitives.get(i);
        if (primitive.getKind() != Gizmo2DDrawList::Kind::POLYGON)
        {
            continue;
        }
        polygons++;
        for (int k = 0; k < primitive.getNumberOfVertices(); k++)
        {
            inside = inside && primitive.getX(k) >= -1.0 && primitive.getX(k) <= roll.getWidth() + 1.0 &&
                     primitive.getY(k) >= -1.0 && primitive.getY(k) <= roll.getHeight() + 1.0;
        }
    }
    EXPECT_GT(polygons, 100);
    EXPECT_TRUE(inside);
}

} // namespace

TEST(PianoRollTest, MakesATrackOfEachChannel)
{
    // Action
    const java::ArrayList<PianoRollTrack> tracks = MidiPianoRollTracks::tracksOf(sequence());

    // Assert
    ASSERT_EQ(16, tracks.size());
    EXPECT_STREQ("Distortion Guitar", tracks.get(0).getName().c_str());
    EXPECT_EQ(1, tracks.get(0).getNumber());
    ASSERT_EQ(1, tracks.get(0).getNoteCount());
    EXPECT_NEAR(2.0, tracks.get(0).getNote(0).getStart(), 1.0e-9);
    EXPECT_NEAR(3.0, tracks.get(0).getNote(0).getEnd(), 1.0e-9);
    EXPECT_EQ(2, tracks.get(0).getNote(0).getEvent());
    EXPECT_EQ(2, tracks.get(0).getMarkerCount());
    EXPECT_EQ(100, tracks.get(0).getVolumeAt(0.5));
    EXPECT_EQ(90, tracks.get(0).getVolumeAt(1.0));
    EXPECT_TRUE(tracks.get(1).isEmpty());
    EXPECT_STREQ("Percussion", tracks.get(9).getName().c_str());
    EXPECT_STREQ("Acoustic Snare", tracks.get(9).getKeyName(38).c_str());
}

TEST(PianoRollTest, PlacesItsPartsWithoutOverlaps)
{
    // Arrange
    const PianoRoll wide = rollOf(1200.0);
    PianoRoll narrow = rollOf(250.0);

    // Action and assert: the strips fill the width, or scroll when they do not fit
    EXPECT_EQ(2, wide.getStripCount());
    EXPECT_NEAR(0.0, wide.getBox(PianoRollPartKind::MIXER_SCROLL, -1).getHeight(), 1.0e-9);
    EXPECT_GT(narrow.getBox(PianoRollPartKind::MIXER_SCROLL, -1).getHeight(), 0.0);
    narrow.moveMixer(1000.0);
    EXPECT_NEAR(250.0, narrow.getStripBox(9).getRight(), 1.0e-9);
    const PianoRollBox note = wide.getNoteBox(wide.getTrack(0).getNote(0));
    const PianoRollPart found = wide.findPart(note.getX() + 5.0, note.getY() + 0.5 * note.getHeight());
    EXPECT_TRUE(found.getKind() == PianoRollPartKind::NOTE);
    EXPECT_EQ(0, found.getTrack());
    EXPECT_NEAR(wide.getSecondSize(), note.getWidth(), 1.0e-9);
    EXPECT_EQ(60, wide.getKeyAt(note.getX(), note.getY() + 0.5 * note.getHeight()));
    EXPECT_TRUE(wide.findPart(-5.0, -5.0).getKind() == PianoRollPartKind::NONE);
}

TEST(PianoRollTest, ZoomsAroundTheSecondThatStays)
{
    // Arrange
    PianoRoll roll = rollOf(1200.0);
    roll.zoomTime(4.0, 0.0);
    roll.setFirstSecond(8.0);
    const double before = roll.getPlaceOf(10.0);

    // Action
    roll.zoomTime(1.5, 10.0);

    // Assert
    EXPECT_NEAR(before, roll.getPlaceOf(10.0), 1.0e-6);
    roll.fit();
    EXPECT_NEAR(0.0, roll.getFirstSecond(), 1.0e-9);
    EXPECT_NEAR(roll.getNotesBox().getWidth(), 20.0 * roll.getSecondSize(), 1.0e-6);
}

TEST(PianoRollTest, PlaysMixesAndPicksWithTheMouse)
{
    // Arrange
    SilentSynthesizer synthesizer;
    FakeSoundDevice device(true);
    MidiDeviceOutput output("test", synthesizer, device);
    MidiPlayer player(sequence(), output);
    PianoRoll roll = rollOf(1200.0);
    PianoRollController controller(roll, &player);
    LastPicked picked;
    controller.setListener(&picked);

    // Action and assert: play and pause
    clickOn(controller, PianoRollPartKind::PLAY, -1);
    EXPECT_TRUE(player.getState() == MidiPlayerState::PLAYING);
    EXPECT_TRUE(controller.isAnimated());
    device.play(52);
    controller.update();
    EXPECT_NEAR(1.0, roll.getPosition(), 0.03);
    clickOn(controller, PianoRollPartKind::PLAY, -1);
    EXPECT_TRUE(roll.isPaused());

    // The mixer
    clickOn(controller, PianoRollPartKind::VOLUME, 0);
    EXPECT_NEAR(63.5, player.getVolume(0), 1.0);
    clickOn(controller, PianoRollPartKind::VOLUME_VALUE, 0);
    EXPECT_EQ(MidiPlayer::OF_THE_SEQUENCE + 0, player.getVolume(0));
    clickOn(controller, PianoRollPartKind::SOLO, 9);
    EXPECT_FALSE(player.isAudible(0));
    EXPECT_TRUE(player.isAudible(9));
    clickOn(controller, PianoRollPartKind::MUTE, 9);
    EXPECT_FALSE(player.isAudible(9));

    // The tracks that are shown, and a note
    clickOn(controller, PianoRollPartKind::TRACK, 9);
    EXPECT_FALSE(roll.getTrack(9).isVisible());
    const PianoRollBox note = roll.getNoteBox(roll.getTrack(0).getNote(0));
    click(controller, note.getX() + 5.0, note.getY() + 0.5 * note.getHeight());
    EXPECT_EQ(2, picked.event);
    EXPECT_EQ(2, roll.getSelectedEvent());
    clickOn(controller, PianoRollPartKind::STOP, -1);
    EXPECT_TRUE(player.getState() == MidiPlayerState::STOPPED);
    controller.dispose();
}

TEST(PianoRollTest, PaintsInsideTheSurface)
{
    // Arrange
    PianoRoll roll = rollOf(700.0);

    // Action / Assert
    expectPaintsInside(roll);
}

TEST(PianoRollTest, PaintsTheFallingNotesInsideTheSurface)
{
    // Arrange
    PianoRoll roll = rollOf(700.0);
    roll.setVertical(true);
    roll.setPlayback(2.5, true, false);
    roll.setPointer(699.0, 1.0);
    roll.setHovered(PianoRollPart(PianoRollPartKind::KEYS, -1, 60));

    // Action / Assert
    expectPaintsInside(roll);
    EXPECT_STREQ("C4: Hi Bongo", roll.getPointerText().c_str());
}

TEST(PianoRollTest, TheCheckBoxChangesTheLayout)
{
    // Arrange
    PianoRoll roll = rollOf(700.0);
    PianoRollController controller(roll, nullptr);

    // Action / Assert
    clickOn(controller, PianoRollPartKind::VERTICAL_LAYOUT, -1);
    EXPECT_TRUE(roll.isVertical());
    EXPECT_TRUE(roll.isFollowing());
    clickOn(controller, PianoRollPartKind::VERTICAL_LAYOUT, -1);
    EXPECT_FALSE(roll.isVertical());
}

TEST(PianoRollTest, TheNotesFallToTheirKeys)
{
    // Arrange
    PianoRoll roll = rollOf(700.0);
    roll.setVertical(true);

    // Action
    roll.setPlayback(2.0, true, false);

    // Assert
    const PianoRollBox note = roll.getNoteBox(roll.getTrack(0).getNote(0));
    const PianoRollBox piano = roll.getBox(PianoRollPartKind::KEYS, -1);
    EXPECT_NEAR(piano.getY(), note.getBottom(), 1.0e-6);
    EXPECT_NEAR(roll.getSecondSize(), note.getHeight(), 1.0e-6);
    const PianoRollPart heard = roll.findPart(note.getX() + 0.5 * note.getWidth(), piano.getBottom() - 3.0);
    EXPECT_TRUE(heard.getKind() == PianoRollPartKind::KEYS);
    EXPECT_EQ(60, heard.getElement());
}

TEST(PianoRollTest, TheKeysOfThePianoDoNotOverlap)
{
    // Arrange
    PianoRoll roll = rollOf(700.0);
    roll.setVertical(true);

    // Action / Assert
    for (int octave = 48; octave <= 60; octave += 12)
    {
        const int whites[] = {0, 2, 4, 5, 7, 9, 11, 12};
        for (int i = 0; i + 1 < 8; i++)
        {
            EXPECT_NEAR(roll.getPianoKeyBox(octave + whites[i]).getRight(),
                        roll.getPianoKeyBox(octave + whites[i + 1]).getX(), 1.0e-6);
        }
    }
    const PianoRollBox black = roll.getPianoKeyBox(61);
    EXPECT_EQ(61, roll.findPart(black.getX() + 0.5 * black.getWidth(), black.getY() + 3.0).getElement());
}

TEST(PianoRollTest, DraggingTheFallingNotesMovesTheMusic)
{
    // Arrange
    PianoRoll roll = rollOf(700.0);
    roll.setVertical(true);
    PianoRollController controller(roll, nullptr);
    const int x = static_cast<int>(roll.getNotesBox().getX()) + 3;
    const int y = static_cast<int>(roll.getNotesBox().getY()) + 10;

    // Action
    controller.processMousePressedEvent(mouseAt(x, y));
    controller.processMouseDraggedEvent(mouseAt(x, y + 100.0));
    controller.processMouseReleasedEvent(mouseAt(x, y + 100.0));

    // Assert
    EXPECT_NEAR(100.0 / roll.getSecondSize(), roll.getPosition(), 1.0e-6);
    EXPECT_NEAR(roll.getPosition(), roll.getFirstSecond(), 1.0e-6);
    roll.moveThumb(PianoRollPartKind::TIME_SCROLL, 0.0);
    EXPECT_NEAR(20.0, roll.getFirstSecond(), 1.0e-6);
}

TEST(PianoRollTest, TheNameOfADrumIsShownOnlyBesideThePointer)
{
    // Arrange
    PianoRoll roll = rollOf(700.0);
    PianoRollController controller(roll, nullptr);
    roll.setVertical(true);
    roll.setPlayback(4.0, false, false);
    const PianoRollBox drum = roll.getNoteBox(roll.getTrack(9).getNote(0));

    // Action / Assert
    EXPECT_STREQ("", roll.getPointerText().c_str());
    EXPECT_TRUE(controller.processMouseMovedEvent(mouseAt(drum.getX() + 3.0, drum.getBottom() - 10.0)));
    EXPECT_STREQ("Acoustic Snare", roll.getPointerText().c_str());
    EXPECT_TRUE(controller.processMouseExitedEvent());
    EXPECT_STREQ("", roll.getPointerText().c_str());
    roll.setVertical(false);
    roll.setHovered(PianoRollPart(PianoRollPartKind::NOTE, 9, 0));
    EXPECT_STREQ("", roll.getPointerText().c_str());
}

TEST(PianoRollTest, ASelectedEventIsSeenAmongTheFallingNotes)
{
    // Arrange
    PianoRoll roll = rollOf(700.0);
    PianoRollController controller(roll, nullptr);
    roll.setVertical(true);
    roll.setPlayback(19.0, false, false);

    // Action
    controller.selectEvent(2);

    // Assert
    EXPECT_NEAR(roll.getPosition(), roll.getFirstSecond(), 1.0e-9);
    EXPECT_TRUE(roll.getNoteBox(roll.getTrack(0).getNote(0)).getBottom() > roll.getNotesBox().getY());
    EXPECT_TRUE(roll.getNoteBox(roll.getTrack(0).getNote(0)).getY() < roll.getNotesBox().getBottom());
}

TEST(PianoRollTest, AsksForTheOutputsAndGoesFromOneToAnother)
{
    // Arrange
    SilentSynthesizer synthesizer;
    FakeSoundDevice inner(true);
    FakeSoundDevice port(true);
    MidiDeviceOutput innerOutput("inner", synthesizer, inner);
    MidiDeviceOutput portOutput("port", synthesizer, port);
    MidiPlayer player(sequence(), innerOutput);
    PianoRoll roll = rollOf(1200.0);
    PianoRollController controller(roll, &player);
    LastPicked listener;
    controller.setListener(&listener);
    java::ArrayList<MidiOutput *> outputs;
    outputs.add(&innerOutput);
    java::ArrayList<MidiOutput *> all;
    all.add(&innerOutput);
    all.add(&portOutput);

    // Action and assert: with one output, the listener is asked for the other ones
    controller.setOutputs(outputs);
    EXPECT_STREQ("inner", roll.getOutputName().c_str());
    clickOn(controller, PianoRollPartKind::OUTPUT, -1);
    EXPECT_EQ(1, listener.requests);
    controller.refuseOutputs("not here");
    EXPECT_STREQ("not here", roll.describe(PianoRollPart(PianoRollPartKind::OUTPUT, -1, -1)).c_str());
    EXPECT_STREQ("not here", roll.describe(PianoRollPart(PianoRollPartKind::NONE, -1, -1)).c_str());
    EXPECT_STREQ("not here", roll.describe(PianoRollPart(PianoRollPartKind::MIXER, -1, -1)).c_str());
    EXPECT_FALSE(controller.hasMoreOutputs());
    controller.setOutputs(all);
    EXPECT_EQ(0, controller.getSelectedOutput());
    EXPECT_STREQ("port", controller.getOutputName(1).c_str());
    controller.playOrPause();
    clickOn(controller, PianoRollPartKind::OUTPUT, -1);
    EXPECT_STREQ("port", roll.getOutputName().c_str());
    EXPECT_FALSE(inner.isOpen());
    EXPECT_TRUE(port.isOpen());
    EXPECT_EQ(1, listener.requests);
    // After the last one, the listener is asked while it may know others, and then the first one comes
    controller.setMoreOutputs(true);
    clickOn(controller, PianoRollPartKind::OUTPUT, -1);
    EXPECT_EQ(2, listener.requests);
    EXPECT_STREQ("port", roll.getOutputName().c_str());
    controller.setMoreOutputs(false);
    clickOn(controller, PianoRollPartKind::OUTPUT, -1);
    EXPECT_STREQ("inner", roll.getOutputName().c_str());
    clickOn(controller, PianoRollPartKind::OUTPUT, -1);
    EXPECT_EQ(2, listener.requests);
    // The port is disconnected
    controller.setOutputs(outputs);
    EXPECT_STREQ("inner", roll.getOutputName().c_str());
    EXPECT_TRUE(inner.isOpen());
    controller.dispose();
}

TEST(PianoRollTest, TheOutputGoesToASecondRowInANarrowRoll)
{
    // Arrange
    PianoRoll wide = rollOf(1200.0);
    PianoRoll narrow = rollOf(590.0);

    // Action
    wide.setOutputName("inner");
    narrow.setOutputName("inner");
    const PianoRollBox outputOfTheWide = wide.getBox(PianoRollPartKind::OUTPUT, -1);
    const PianoRollBox outputOfTheNarrow = narrow.getBox(PianoRollPartKind::OUTPUT, -1);

    // Assert
    EXPECT_NEAR(wide.getBox(PianoRollPartKind::PLAY, -1).getY(), outputOfTheWide.getY(), 1.0e-9);
    EXPECT_NEAR(narrow.getBox(PianoRollPartKind::PLAY, -1).getY() + PianoRoll::ROLL_BAR_HEIGHT,
                outputOfTheNarrow.getY(), 1.0e-9);
    EXPECT_TRUE(outputOfTheNarrow.getRight() < narrow.getWidth());
    EXPECT_NEAR(narrow.getRollBarBox().getBottom() + PianoRoll::RULER_HEIGHT, narrow.getNotesBox().getY(), 1.0e-9);
}
