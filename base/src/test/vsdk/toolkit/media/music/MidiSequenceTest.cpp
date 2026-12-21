#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/media/music/GeneralMidi.h"
#include "vsdk/toolkit/media/music/MidiEvent.h"
#include "vsdk/toolkit/media/music/MidiNote.h"
#include "vsdk/toolkit/media/music/MidiSequence.h"
#include "vsdk/toolkit/media/music/MidiTempoMap.h"
#include "vsdk/toolkit/media/music/MidiTrack.h"

/**
The tests of MidiSequence, MidiTempoMap, MidiNote and GeneralMidi.
*/
class MidiSequenceTest : public ::testing::Test
{
  protected:
    static MidiSequence sequenceOf(int division, const MidiTrack &track);

    static MidiEvent note(int tick, int channel, int key, int velocity);
};

MidiSequence MidiSequenceTest::sequenceOf(int division, const MidiTrack &track)
{
    java::ArrayList<MidiTrack> tracks;
    tracks.add(track);
    return MidiSequence(MidiSequence::SIMULTANEOUS_TRACKS, division, tracks);
}

MidiEvent MidiSequenceTest::note(int tick, int channel, int key, int velocity)
{
    return MidiEvent::ofChannel(tick, MidiEventCommand::NOTE_ON, channel, key, velocity);
}

TEST_F(MidiSequenceTest, PutsTheEventsOfTheTracksInOrder)
{
    // Arrange
    MidiTrack first;
    first.addEvent(note(0, 0, 60, 1));
    first.addEvent(note(20, 0, 60, 2));
    MidiTrack second;
    second.addEvent(note(10, 1, 60, 3));
    second.addEvent(note(20, 1, 60, 4));
    second.addEvent(note(30, 1, 60, 5));
    java::ArrayList<MidiTrack> tracks;
    tracks.add(first);
    tracks.add(second);
    const MidiSequence sequence(MidiSequence::SIMULTANEOUS_TRACKS, 96, tracks);

    // Action
    const java::ArrayList<MidiEvent> events = sequence.getEventsInOrder();

    // Assert: at the same tick, the first track goes before
    ASSERT_EQ(5, events.size());
    const int velocities[] = {1, 3, 2, 4, 5};
    for (int i = 0; i < 5; i++)
    {
        EXPECT_EQ(velocities[i], events.get(i).getData(1));
    }
    EXPECT_EQ(30, sequence.getLastTick());
}

TEST_F(MidiSequenceTest, GivesTheSecondsOfTheTicksWithTheChangesOfTempo)
{
    // Arrange: a quarter note of half a second, and of a quarter of a second from the tick 200
    java::ArrayList<int> fast;
    fast.add(0x03);
    fast.add(0xD0);
    fast.add(0x90);
    MidiTrack track;
    track.addEvent(MidiEvent::ofMeta(200, MidiEventMetaType::TEMPO, fast));
    const MidiTempoMap map(sequenceOf(100, track));

    // Action and assert
    EXPECT_NEAR(0.5, map.getSeconds(100), 1e-9);
    EXPECT_NEAR(1.0, map.getSeconds(200), 1e-9);
    EXPECT_NEAR(1.25, map.getSeconds(300), 1e-9);
    EXPECT_NEAR(100.0, map.getTick(0.5), 1e-9);
    EXPECT_NEAR(300.0, map.getTick(1.25), 1e-9);
}

TEST_F(MidiSequenceTest, GivesTheSecondsOfASmpteDivision)
{
    // Arrange: 25 frames in a second, 40 ticks in a frame
    const MidiTempoMap map(sequenceOf(((256 - 25) << 8) | 40, MidiTrack()));

    // Action and assert
    EXPECT_NEAR(1.0, map.getSeconds(1000), 1e-9);
}

TEST_F(MidiSequenceTest, MakesTheNotesOfTheEvents)
{
    // Arrange: a key released, one pressed again before, one silenced, and one that nothing releases
    MidiTrack track;
    track.addEvent(note(0, 0, 60, 100));
    track.addEvent(note(5, 0, 62, 90));
    track.addEvent(note(10, 0, 60, 0));
    track.addEvent(note(15, 0, 62, 80));
    track.addEvent(MidiEvent::ofController(20, 0, MidiEventController::ALL_NOTES_OFF, 0));
    track.addEvent(note(22, 9, 38, 70));
    track.addEvent(MidiEvent::ofMeta(40, MidiEventMetaType::END_OF_TRACK, java::ArrayList<int>()));

    // Action
    const java::ArrayList<MidiNote> notes = MidiNote::notesOf(track);

    // Assert: channel, key, velocity, start, end and event of each one
    const int expected[][6] = {
        {0, 60, 100, 0, 10, 0}, {0, 62, 90, 5, 15, 1}, {0, 62, 80, 15, 20, 3}, {9, 38, 70, 22, 40, 5}};
    ASSERT_EQ(4, notes.size());
    for (int i = 0; i < 4; i++)
    {
        const MidiNote &made = notes.get(i);
        EXPECT_EQ(expected[i][0], made.getChannel());
        EXPECT_EQ(expected[i][1], made.getKey());
        EXPECT_EQ(expected[i][2], made.getVelocity());
        EXPECT_EQ(expected[i][3], made.getStartTick());
        EXPECT_EQ(expected[i][4], made.getEndTick());
        EXPECT_EQ(expected[i][5], made.getEventIndex());
    }
}

TEST_F(MidiSequenceTest, NamesWhatGeneralMidiDefines)
{
    // Action and assert
    EXPECT_STREQ("Acoustic Grand Piano", GeneralMidi::getProgramName(0).c_str());
    EXPECT_STREQ("Gunshot", GeneralMidi::getProgramName(127).c_str());
    EXPECT_STREQ("C4", GeneralMidi::getNoteName(60).c_str());
    EXPECT_STREQ("C-1", GeneralMidi::getNoteName(0).c_str());
    EXPECT_STREQ("Acoustic Bass Drum", GeneralMidi::getKeyName(9, 35).c_str());
    EXPECT_STREQ("Open Triangle", GeneralMidi::getKeyName(9, 81).c_str());
    EXPECT_STREQ("B1", GeneralMidi::getKeyName(0, 35).c_str());
    EXPECT_TRUE(GeneralMidi::isBlackKey(61));
    EXPECT_STREQ("channel 10: note on Closed Hi-Hat, velocity 90", note(0, 9, 42, 90).describe().c_str());
    EXPECT_STREQ("channel 1: pitch bend -64",
                 MidiEvent::ofChannel(0, MidiEventCommand::PITCH_BEND, 0, 0x40, 0x3F).describe().c_str());
}
