#include <gtest/gtest.h>

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/media/music/GeneralMidi.h"
#include "vsdk/toolkit/media/music/MidiEvent.h"
#include "vsdk/toolkit/media/music/MidiEventCommand.h"
#include "vsdk/toolkit/media/music/MidiEventController.h"
#include "vsdk/toolkit/media/music/MidiSequence.h"
#include "vsdk/toolkit/media/music/MidiTrack.h"
#include "vsdk/toolkit/media/music/synthesis/SampledInstrument.h"
#include "vsdk/toolkit/media/music/synthesis/SampledInstrumentBank.h"
#include "vsdk/toolkit/media/music/synthesis/SampledSynthesizer.h"

/**
The tests of SampledSynthesizer and its instruments, with their helpers.
*/
class SampledSynthesizerTest : public ::testing::Test
{
  protected:
    static const int RATE = 44100;
    /// The frames of a wave of the sound of the tests
    static const int WAVE = 100;

    /**
    Some waves of a sine, at the pitch of the A of 440 Hz
    */
    static SampledRegion sine(int waves);

    static SampledInstrumentMap mapOfAll();

    static void addTo(SampledInstrumentBank &bank, const char *file, const SampledRegion &region);

    static int crossingsOf(const java::ArrayList<short> &samples, int side);

    static int loudestOf(const java::ArrayList<short> &samples, int side);

    static java::ArrayList<short> second(SampledSynthesizer &synthesizer);
};

const int SampledSynthesizerTest::RATE;
const int SampledSynthesizerTest::WAVE;

SampledRegion SampledSynthesizerTest::sine(int waves)
{
    java::ArrayList<short> samples;
    for (int i = 0; i < waves * WAVE; i++)
    {
        samples.add(static_cast<short>(20000.0 * java::Math::sin(2.0 * java::Math::PI * i / WAVE)));
    }
    return SampledRegion(samples, 440 * WAVE, 69.0);
}

SampledInstrumentMap SampledSynthesizerTest::mapOfAll()
{
    SampledInstrumentMap map;
    for (int i = 0; i < GeneralMidi::PROGRAMS; i++)
    {
        map.setProgramFile(i, i == 5 ? "other" : "sine");
    }
    map.setPercussionFile(40, "drum");
    return map;
}

void SampledSynthesizerTest::addTo(SampledInstrumentBank &bank, const char *file, const SampledRegion &region)
{
    java::ArrayList<SampledRegion> regions;
    regions.add(region);
    bank.addInstrument(file, new SampledInstrument(file, regions));
}

int SampledSynthesizerTest::crossingsOf(const java::ArrayList<short> &samples, int side)
{
    int crossings = 0;
    for (int i = 1; i < samples.size() / 2; i++)
    {
        if (samples.get(2 * i - 2 + side) < 0 && samples.get(2 * i + side) >= 0)
        {
            crossings++;
        }
    }
    return crossings;
}

int SampledSynthesizerTest::loudestOf(const java::ArrayList<short> &samples, int side)
{
    int loudest = 0;
    for (int i = side; i < samples.size(); i += 2)
    {
        const int sample = samples.get(i) < 0 ? -samples.get(i) : samples.get(i);
        if (sample > loudest)
        {
            loudest = sample;
        }
    }
    return loudest;
}

java::ArrayList<short> SampledSynthesizerTest::second(SampledSynthesizer &synthesizer)
{
    short *samples = new short[2 * RATE];
    synthesizer.render(samples, 0, RATE);
    java::ArrayList<short> list;
    for (int i = 0; i < 2 * RATE; i++)
    {
        list.add(samples[i]);
    }
    delete[] samples;
    return list;
}

TEST_F(SampledSynthesizerTest, PlaysAKeyAtItsFrequency)
{
    // Arrange
    SampledInstrumentBank bank(mapOfAll());
    SampledRegion region = sine(4);
    region.setLoop(WAVE, 3 * WAVE, false);
    addTo(bank, "sine", region);
    SampledSynthesizer synthesizer(bank);

    // Action: an octave over the A of 440 Hz, and bent two semitones
    const int silence = loudestOf(second(synthesizer), 0);
    synthesizer.processEvent(MidiEvent::ofChannel(0, MidiEventCommand::NOTE_ON, 0, 81, 127));
    const java::ArrayList<short> note = second(synthesizer);
    synthesizer.processEvent(MidiEvent::ofChannel(0, MidiEventCommand::PITCH_BEND, 0, 127, 127));
    const java::ArrayList<short> bent = second(synthesizer);
    synthesizer.processEvent(MidiEvent::ofChannel(0, MidiEventCommand::NOTE_OFF, 0, 81, 0));
    second(synthesizer);
    const java::ArrayList<short> after = second(synthesizer);

    // Assert
    EXPECT_EQ(0, silence);
    EXPECT_NEAR(880.0, crossingsOf(note, 0), 2.0);
    EXPECT_NEAR(987.8, crossingsOf(bent, 0), 2.0);
    EXPECT_GT(loudestOf(note, 0), 1000);
    EXPECT_EQ(0, loudestOf(after, 0));
}

TEST_F(SampledSynthesizerTest, PlaysTheLoopsOfBothWays)
{
    // Arrange: the half of a wave between its highest and its lowest points, forward and backward, is the whole one
    SampledInstrumentBank bank(mapOfAll());
    SampledRegion region = sine(2);
    region.setLoop(0.25 * WAVE, 0.75 * WAVE, true);
    addTo(bank, "sine", region);
    SampledSynthesizer synthesizer(bank);

    // Action
    synthesizer.processEvent(MidiEvent::ofChannel(0, MidiEventCommand::NOTE_ON, 0, 69, 127));
    const java::ArrayList<short> note = second(synthesizer);

    // Assert
    EXPECT_NEAR(440.0, crossingsOf(note, 0), 2.0);
    EXPECT_DOUBLE_EQ(WAVE, region.getLoopLength());
    EXPECT_EQ(region.getSamples().get(74), region.getPlayedSample(75));
    EXPECT_EQ(region.getSamples().get(25), region.getPlayedSample(124));
    EXPECT_EQ(region.getSamples().get(25), region.getPlayedSample(125));
}

TEST_F(SampledSynthesizerTest, FollowsTheEnvelope)
{
    // Arrange: 6 decibels less after the attack, held there, and a release of a tenth of a second
    const double levels[6] = {0.0, 6.0206, 6.0206, 96.0, 96.0, 96.0};
    const double speeds[6] = {60000.0, 60000.0, 60000.0, 900.0, 900.0, 900.0};
    SampledInstrumentBank bank(mapOfAll());
    SampledRegion region = sine(4);
    region.setLoop(WAVE, 3 * WAVE, false);
    addTo(bank, "other", region);
    region.setEnvelope(SampledEnvelope(levels, speeds, true));
    addTo(bank, "sine", region);
    SampledSynthesizer synthesizer(bank);

    // Action
    synthesizer.processEvent(MidiEvent::ofChannel(0, MidiEventCommand::PROGRAM_CHANGE, 0, 5, 0));
    synthesizer.processEvent(MidiEvent::ofChannel(0, MidiEventCommand::NOTE_ON, 0, 69, 127));
    const int flat = loudestOf(second(synthesizer), 0);
    synthesizer.reset(RATE);
    synthesizer.processEvent(MidiEvent::ofChannel(0, MidiEventCommand::NOTE_ON, 0, 69, 127));
    second(synthesizer);
    const int held = loudestOf(second(synthesizer), 0);
    synthesizer.processEvent(MidiEvent::ofChannel(0, MidiEventCommand::NOTE_OFF, 0, 69, 0));
    second(synthesizer);
    const int released = loudestOf(second(synthesizer), 0);

    // Assert
    EXPECT_NEAR(0.5, static_cast<double>(held) / flat, 0.02);
    EXPECT_EQ(0, released);
}

TEST_F(SampledSynthesizerTest, PlaysThePercussionUntilItsEnd)
{
    // Arrange: a sound of one second, whose key is released at once
    SampledInstrumentBank bank(mapOfAll());
    addTo(bank, "drum", sine(440));
    SampledSynthesizer synthesizer(bank);

    // Action
    synthesizer.processEvent(MidiEvent::ofChannel(0, MidiEventCommand::NOTE_ON, 9, 41, 127));
    const int missing = loudestOf(second(synthesizer), 0);
    synthesizer.processEvent(MidiEvent::ofChannel(0, MidiEventCommand::NOTE_ON, 9, 40, 127));
    synthesizer.processEvent(MidiEvent::ofChannel(0, MidiEventCommand::NOTE_OFF, 9, 40, 0));
    second(synthesizer);
    const int later = loudestOf(second(synthesizer), 0);
    for (int i = 0; i < 4; i++)
    {
        second(synthesizer);
    }
    const int ended = loudestOf(second(synthesizer), 0);

    // Assert: the key 40 is 29 semitones under the pitch of the sound, so that it lasts more than five seconds
    EXPECT_EQ(0, missing);
    EXPECT_GT(later, 1000);
    EXPECT_EQ(0, ended);
}

TEST_F(SampledSynthesizerTest, PlacesTheSoundBetweenBothSides)
{
    // Arrange: a sound at the right, in a channel at the center and then at the left
    SampledInstrumentBank bank(mapOfAll());
    SampledRegion region = sine(4);
    region.setLoop(WAVE, 3 * WAVE, false);
    region.setBalance(1.0);
    addTo(bank, "sine", region);
    SampledSynthesizer synthesizer(bank);

    // Action
    synthesizer.processEvent(MidiEvent::ofChannel(0, MidiEventCommand::NOTE_ON, 0, 69, 127));
    const java::ArrayList<short> right = second(synthesizer);
    synthesizer.processEvent(MidiEvent::ofChannel(0, MidiEventCommand::CONTROL_CHANGE, 0,
                                                  MidiEventControllerUtil::getNumber(MidiEventController::PAN), 0));
    second(synthesizer);
    const java::ArrayList<short> center = second(synthesizer);
    synthesizer.setChannelAudible(0, false);
    second(synthesizer);
    const java::ArrayList<short> muted = second(synthesizer);

    // Assert
    EXPECT_EQ(0, loudestOf(right, 0));
    EXPECT_GT(loudestOf(right, 1), 1000);
    EXPECT_NEAR(1.0, static_cast<double>(loudestOf(center, 0)) / loudestOf(center, 1), 0.05);
    EXPECT_EQ(0, loudestOf(muted, 1));
}

TEST_F(SampledSynthesizerTest, ChoosesTheRegionOfAKey)
{
    // Arrange
    java::ArrayList<SampledRegion> regions;
    SampledRegion low = sine(1);
    low.setPitches(0.0, 60.0);
    SampledRegion high = sine(2);
    high.setPitches(80.0, 90.0);
    regions.add(high);
    regions.add(low);
    const SampledInstrument instrument("two", regions);

    // Action and assert: the key 70 is of none, and both have the same pitch
    EXPECT_EQ(WAVE, instrument.getRegionOfKey(60).getSamples().size());
    EXPECT_EQ(2 * WAVE, instrument.getRegionOfKey(80).getSamples().size());
    EXPECT_EQ(2 * WAVE, instrument.getRegionOfKey(70).getSamples().size());
}

TEST_F(SampledSynthesizerTest, NamesTheFilesOfAMusic)
{
    // Arrange
    SampledInstrumentMap map = mapOfAll();
    MidiTrack track;
    track.addEvent(MidiEvent::ofChannel(0, MidiEventCommand::PROGRAM_CHANGE, 1, 5, 0));
    track.addEvent(MidiEvent::ofChannel(0, MidiEventCommand::NOTE_ON, 1, 60, 100));
    track.addEvent(MidiEvent::ofChannel(1, MidiEventCommand::NOTE_ON, 1, 61, 100));
    track.addEvent(MidiEvent::ofChannel(2, MidiEventCommand::NOTE_ON, 9, 40, 100));
    track.addEvent(MidiEvent::ofChannel(2, MidiEventCommand::NOTE_ON, 9, 41, 100));
    java::ArrayList<MidiTrack> tracks;
    tracks.add(track);

    // Action
    const java::ArrayList<java::String> files = map.getFilesOf(MidiSequence(0, 70, tracks));

    // Assert
    ASSERT_EQ(2, files.size());
    EXPECT_STREQ("other", files.get(0).c_str());
    EXPECT_STREQ("drum", files.get(1).c_str());
    EXPECT_EQ(3, map.getFiles().size());
}
