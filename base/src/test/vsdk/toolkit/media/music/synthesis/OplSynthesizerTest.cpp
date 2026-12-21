#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/media/music/GeneralMidi.h"
#include "vsdk/toolkit/media/music/MidiEvent.h"
#include "vsdk/toolkit/media/music/synthesis/FmInstrument.h"
#include "vsdk/toolkit/media/music/synthesis/FmInstrumentBank.h"
#include "vsdk/toolkit/media/music/synthesis/FmOperator.h"
#include "vsdk/toolkit/media/music/synthesis/FmVoice.h"
#include "vsdk/toolkit/media/music/synthesis/OplRegisters.h"
#include "vsdk/toolkit/media/music/synthesis/OplSynthesizer.h"

namespace
{

constexpr int RATE = 44100;
/// What the channels without a note give, as the ones of the chip
constexpr double NOISE = 20.0;

/**
Instruments of a sine that starts and ends at once: their modulators are silent
*/
FmInstrumentBank bankOf(bool doubleVoice)
{
    const FmVoice voice = OplRegisters::voiceOf(OplRegisters::operatorOf(0x21, 0x3F, 0xF0, 0x0F, 0),
                                                OplRegisters::operatorOf(0x21, 0x00, 0xF0, 0x0F, 0), 0, 0);
    java::ArrayList<FmInstrument> programs;
    for (int i = 0; i < GeneralMidi::PROGRAMS; i++)
    {
        programs.add(FmInstrument("wave", FmInstrument::NO_FIXED_KEY, voice, voice, doubleVoice, 0.0));
    }
    return FmInstrumentBank(programs, java::ArrayList<FmInstrument>(), 35);
}

int crossingsOf(const java::ArrayList<short> &samples, int side)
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

int loudestOf(const java::ArrayList<short> &samples, int side)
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

java::ArrayList<short> second(OplSynthesizer &synthesizer)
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

} // namespace

TEST(OplSynthesizerTest, PlaysAKeyAtItsFrequency)
{
    // Arrange
    OplSynthesizer synthesizer(bankOf(false));
    synthesizer.reset(RATE);

    // Action: the A of 440 Hz, and bent two semitones
    const int silence = loudestOf(second(synthesizer), 0);
    synthesizer.processEvent(MidiEvent::ofChannel(0, MidiEventCommand::NOTE_ON, 0, 69, 127));
    const java::ArrayList<short> note = second(synthesizer);
    synthesizer.processEvent(MidiEvent::ofChannel(0, MidiEventCommand::PITCH_BEND, 0, 127, 127));
    const java::ArrayList<short> bent = second(synthesizer);
    synthesizer.processEvent(MidiEvent::ofChannel(0, MidiEventCommand::NOTE_OFF, 0, 69, 0));
    second(synthesizer);
    const int after = loudestOf(second(synthesizer), 0);

    // Assert
    EXPECT_NEAR(0.0, silence, NOISE);
    EXPECT_NEAR(440.0, crossingsOf(note, 0), 2.0);
    EXPECT_GT(loudestOf(note, 0), 1000);
    EXPECT_NEAR(493.9, crossingsOf(bent, 0), 2.0);
    EXPECT_NEAR(0.0, after, NOISE);
}

TEST(OplSynthesizerTest, ObeysTheControllersOfTheChannel)
{
    // Arrange
    OplSynthesizer synthesizer(bankOf(false));
    synthesizer.reset(RATE);
    synthesizer.processEvent(MidiEvent::ofChannel(0, MidiEventCommand::NOTE_ON, 2, 60, 127));

    // Action
    const java::ArrayList<short> both = second(synthesizer);
    synthesizer.processEvent(MidiEvent::ofController(0, 2, MidiEventController::PAN, 0));
    second(synthesizer);
    const java::ArrayList<short> left = second(synthesizer);
    synthesizer.processEvent(MidiEvent::ofController(0, 2, MidiEventController::VOLUME, 50));
    second(synthesizer);
    const int softer = loudestOf(second(synthesizer), 0);
    synthesizer.processEvent(MidiEvent::ofController(0, 2, MidiEventController::VOLUME, 0));
    second(synthesizer);
    const int silent = loudestOf(second(synthesizer), 0);
    synthesizer.processEvent(MidiEvent::ofController(0, 2, MidiEventController::VOLUME, 127));
    synthesizer.setChannelAudible(2, false);
    second(synthesizer);
    const int muted = loudestOf(second(synthesizer), 0);
    synthesizer.setChannelAudible(2, true);

    // Assert: the note goes on while its channel is not heard
    EXPECT_NEAR(loudestOf(both, 0), loudestOf(both, 1), NOISE);
    EXPECT_NEAR(0.0, loudestOf(left, 1), NOISE);
    EXPECT_TRUE(softer > NOISE && softer < loudestOf(left, 0) / 2);
    EXPECT_NEAR(0.0, silent, NOISE);
    EXPECT_NEAR(0.0, muted, NOISE);
    EXPECT_GT(loudestOf(second(synthesizer), 0), 1000);
}

TEST(OplSynthesizerTest, TheNotesThatDoNotFitTakeTheSecondVoicesFirst)
{
    // Arrange: nine notes of two voices take the 18 channels
    OplSynthesizer synthesizer(bankOf(true));
    synthesizer.reset(RATE);
    synthesizer.processEvent(MidiEvent::ofChannel(0, MidiEventCommand::NOTE_ON, 0, 69, 127));
    synthesizer.processEvent(MidiEvent::ofController(0, 1, MidiEventController::PAN, 127));
    for (int i = 0; i < 12; i++)
    {
        synthesizer.processEvent(MidiEvent::ofChannel(0, MidiEventCommand::NOTE_ON, 1, 40 + i, 127));
    }

    // Action: the channel 0 is the only one heard at the left
    const java::ArrayList<short> samples = second(synthesizer);

    // Assert: its first note is heard yet
    EXPECT_NEAR(440.0, crossingsOf(samples, 0), 2.0);
    EXPECT_GT(loudestOf(samples, 0), 1000);
}

TEST(OplSynthesizerTest, TheOpl2HasNineChannelsAndOneSide)
{
    // Arrange
    OplSynthesizer synthesizer(bankOf(false), false);
    synthesizer.reset(RATE);
    synthesizer.processEvent(MidiEvent::ofController(0, 0, MidiEventController::PAN, 0));
    synthesizer.processEvent(MidiEvent::ofChannel(0, MidiEventCommand::NOTE_ON, 0, 69, 127));

    // Action: a note at the left, then muted, and then nine notes more
    const java::ArrayList<short> note = second(synthesizer);
    synthesizer.setChannelAudible(0, false);
    second(synthesizer);
    const int muted = loudestOf(second(synthesizer), 0);
    for (int i = 0; i < 9; i++)
    {
        synthesizer.processEvent(MidiEvent::ofChannel(0, MidiEventCommand::NOTE_ON, 1, 40 + i, 127));
    }
    for (int i = 0; i < 9; i++)
    {
        synthesizer.processEvent(MidiEvent::ofChannel(0, MidiEventCommand::NOTE_OFF, 1, 40 + i, 0));
    }
    synthesizer.setChannelAudible(0, true);
    second(synthesizer);

    // Assert: the sides are equal, what is muted has the last level, and the last note took its channel
    EXPECT_NEAR(440.0, crossingsOf(note, 1), 2.0);
    EXPECT_EQ(loudestOf(note, 0), loudestOf(note, 1));
    EXPECT_GT(loudestOf(note, 0), 1000);
    EXPECT_LT(muted, loudestOf(note, 0) / 100);
    EXPECT_NEAR(0.0, loudestOf(second(synthesizer), 0), NOISE);
}
