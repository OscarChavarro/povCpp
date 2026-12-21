#include <gtest/gtest.h>

#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/media/music/FakeSoundDevice.h"
#include "vsdk/toolkit/media/music/GeneralMidi.h"
#include "vsdk/toolkit/media/music/MidiDeviceOutput.h"
#include "vsdk/toolkit/media/music/MidiEvent.h"
#include "vsdk/toolkit/media/music/MidiPlayer.h"
#include "vsdk/toolkit/media/music/MidiPlayerState.h"
#include "vsdk/toolkit/media/music/MidiSequence.h"
#include "vsdk/toolkit/media/music/MidiSequencer.h"
#include "vsdk/toolkit/media/music/MidiSynthesizer.h"
#include "vsdk/toolkit/media/music/MidiTrack.h"

namespace
{

/**
Keeps the events that it receives and gives the frames of each one
*/
class ListeningSynthesizer : public MidiSynthesizer
{
  public:
    java::ArrayList<java::String> heard;
    int framesSinceReset;
    bool audible[GeneralMidi::CHANNELS];

    ListeningSynthesizer() : heard(), framesSinceReset(0), audible()
    {
    }

    void reset(int) override
    {
        heard.clear();
        framesSinceReset = 0;
    }

    void processEvent(const MidiEvent &event) override
    {
        heard.add(java::String::valueOf(framesSinceReset) + " " + event.describe());
    }

    void setChannelAudible(int channel, bool inAudible) override
    {
        audible[channel] = inAudible;
    }

    void render(short *, int, int frames) override
    {
        framesSinceReset += frames;
    }
};

/**
At 100 ticks in a second: a program and a volume at the start, a note in the second 1 and its end in the 3
*/
MidiSequence sequence()
{
    MidiTrack track;
    track.addEvent(MidiEvent::ofChannel(0, MidiEventCommand::PROGRAM_CHANGE, 0, 30, 0));
    track.addEvent(MidiEvent::ofController(0, 0, MidiEventController::VOLUME, 90));
    track.addEvent(MidiEvent::ofChannel(100, MidiEventCommand::NOTE_ON, 0, 60, 100));
    track.addEvent(MidiEvent::ofChannel(300, MidiEventCommand::NOTE_OFF, 0, 60, 0));
    java::ArrayList<MidiTrack> tracks;
    tracks.add(track);
    return MidiSequence(MidiSequence::ONE_TRACK, 50, tracks);
}

} // namespace

TEST(MidiPlayerTest, GivesEachEventAtItsFrame)
{
    // Arrange
    ListeningSynthesizer synthesizer;
    FakeSoundDevice device(true);
    MidiDeviceOutput output("test", synthesizer, device);
    MidiPlayer player(sequence(), output);

    // Action
    EXPECT_TRUE(player.play());
    device.play(51);

    // Assert: the period of a fiftieth of a second does not move the note
    ASSERT_EQ(3, synthesizer.heard.size());
    EXPECT_STREQ("0 channel 1: program 30 Distortion Guitar", synthesizer.heard.get(0).c_str());
    EXPECT_STREQ("0 channel 1: volume 90", synthesizer.heard.get(1).c_str());
    EXPECT_STREQ("44100 channel 1: note on C4, velocity 100", synthesizer.heard.get(2).c_str());
    EXPECT_TRUE(player.getState() == MidiPlayerState::PLAYING);
    EXPECT_NEAR(0.99, player.getPosition(), 0.011);
    EXPECT_NEAR(3.0, player.getDuration(), 1.0e-9);
    player.dispose();
    EXPECT_FALSE(device.isOpen());
}

TEST(MidiPlayerTest, GoesToAPositionWithTheValuesThatTheEventsBeforeItLeft)
{
    // Arrange
    ListeningSynthesizer synthesizer;
    FakeSoundDevice device(true);
    MidiDeviceOutput output("test", synthesizer, device);
    MidiPlayer player(sequence(), output);

    // Action
    player.seek(2.0);

    // Assert: the note that started before is not heard
    EXPECT_TRUE(player.getState() == MidiPlayerState::PAUSED);
    EXPECT_TRUE(player.play());
    EXPECT_EQ(2, synthesizer.heard.size());
    device.play(51);
    ASSERT_EQ(3, synthesizer.heard.size());
    EXPECT_STREQ("44100 channel 1: note off C4", synthesizer.heard.get(2).c_str());
    player.pause();
    EXPECT_TRUE(player.getState() == MidiPlayerState::PAUSED);
    EXPECT_NEAR(2.99, player.getPosition(), 0.011);
    player.stop();
    EXPECT_NEAR(0.0, player.getPosition(), 1.0e-9);
}

TEST(MidiPlayerTest, KeepsTheVolumeOfTheUserOverTheOneOfTheSequence)
{
    // Arrange
    ListeningSynthesizer synthesizer;
    FakeSoundDevice device(true);
    MidiDeviceOutput output("test", synthesizer, device);
    MidiPlayer player(sequence(), output);

    // Action
    player.setVolume(0, 20);
    player.setAudible(3, false);
    player.play();
    device.play(1);

    // Assert
    ASSERT_EQ(2, synthesizer.heard.size());
    EXPECT_STREQ("0 channel 1: volume 20", synthesizer.heard.get(0).c_str());
    EXPECT_FALSE(synthesizer.audible[3]);
    EXPECT_TRUE(synthesizer.audible[0]);
    player.setVolume(0, MidiPlayer::OF_THE_SEQUENCE);
    ASSERT_EQ(3, synthesizer.heard.size());
    EXPECT_STREQ("882 channel 1: volume 90", synthesizer.heard.get(2).c_str());
}

TEST(MidiPlayerTest, StopsAfterTheLastNoteFades)
{
    // Arrange
    ListeningSynthesizer synthesizer;
    FakeSoundDevice device(true);
    MidiDeviceOutput output("test", synthesizer, device);
    MidiPlayer player(sequence(), output);
    FakeSoundDevice missing(false);
    MidiDeviceOutput silentOutput("silent", synthesizer, missing);
    MidiPlayer silent(sequence(), silentOutput);

    // Action and assert
    player.play();
    device.play(190);
    player.update();
    EXPECT_TRUE(player.getState() == MidiPlayerState::PLAYING);
    device.play(13);
    player.update();
    EXPECT_TRUE(player.getState() == MidiPlayerState::STOPPED);
    EXPECT_FALSE(device.isOpen());
    EXPECT_FALSE(silent.play());
    EXPECT_TRUE(silent.getState() == MidiPlayerState::STOPPED);
}

TEST(MidiPlayerTest, GoesOnInAnotherOutput)
{
    // Arrange
    ListeningSynthesizer first;
    ListeningSynthesizer second;
    FakeSoundDevice firstDevice(true);
    FakeSoundDevice secondDevice(true);
    MidiDeviceOutput firstOutput("first", first, firstDevice);
    MidiDeviceOutput secondOutput("second", second, secondDevice);
    MidiPlayer player(sequence(), firstOutput);
    player.play();
    firstDevice.play(102);

    // Action
    player.setOutput(secondOutput);

    // Assert: the first one is silent, and the second one has the values of the channels and the next note
    EXPECT_TRUE(player.getState() == MidiPlayerState::PLAYING);
    EXPECT_FALSE(firstDevice.isOpen());
    EXPECT_TRUE(secondDevice.isOpen());
    EXPECT_EQ(0, first.heard.size());
    EXPECT_NEAR(2.0, player.getPosition(), 0.03);
    secondDevice.play(52);
    EXPECT_EQ(3, second.heard.size());
    player.dispose();
}

TEST(MidiPlayerTest, TheSequencerStartsAgainAtItsLastEventWhenItLoops)
{
    // Arrange
    ListeningSynthesizer synthesizer;
    FakeSoundDevice device(true);
    MidiSequencer sequencer(sequence(), synthesizer, device);
    sequencer.setLooping(true);

    // Action: the last event is in the second 3
    EXPECT_TRUE(sequencer.play(0.0));
    device.play(151);
    const double end = sequencer.getPosition();
    const long int heardAtTheEnd = synthesizer.heard.size();
    device.play(51);

    // Assert: the channels have the values of General MIDI, and then the first events, in the same frame
    ASSERT_EQ(4 + 6 * GeneralMidi::CHANNELS + 2, heardAtTheEnd);
    EXPECT_STREQ("132300 channel 1: note off C4", synthesizer.heard.get(3).c_str());
    EXPECT_STREQ("132300 channel 1: volume 90", synthesizer.heard.get(heardAtTheEnd - 1).c_str());
    ASSERT_EQ(heardAtTheEnd + 1, synthesizer.heard.size());
    EXPECT_STREQ("176400 channel 1: note on C4, velocity 100", synthesizer.heard.get(heardAtTheEnd).c_str());
    EXPECT_NEAR(2.99, end, 0.011);
    EXPECT_NEAR(1.01, sequencer.getPosition(), 0.011);
    sequencer.stop();
}
