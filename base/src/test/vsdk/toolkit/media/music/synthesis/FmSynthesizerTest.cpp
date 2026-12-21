#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/media/music/GeneralMidi.h"
#include "vsdk/toolkit/media/music/MidiEvent.h"
#include "vsdk/toolkit/media/music/synthesis/FmInstrument.h"
#include "vsdk/toolkit/media/music/synthesis/FmInstrumentBank.h"
#include "vsdk/toolkit/media/music/synthesis/FmOperator.h"
#include "vsdk/toolkit/media/music/synthesis/FmSynthesizer.h"
#include "vsdk/toolkit/media/music/synthesis/FmVoice.h"
#include "vsdk/toolkit/media/music/synthesis/OplRegisters.h"

/**
The tests of FmSynthesizer and OplRegisters, with their helpers.
*/
class FmSynthesizerTest : public ::testing::Test
{
  protected:
    static const int RATE = 44100;

    /**
    Instruments of one wave that starts and ends at once: their modulators are silent
    */
    static FmInstrumentBank bankOf(int waveform);

    static int crossingsOf(const java::ArrayList<short> &samples, int side);

    static int loudestOf(const java::ArrayList<short> &samples, int side);

    static java::ArrayList<short> second(FmSynthesizer &synthesizer);
};

FmInstrumentBank FmSynthesizerTest::bankOf(int waveform)
{
    const FmVoice voice = OplRegisters::voiceOf(OplRegisters::operatorOf(0x21, 0x3F, 0xF0, 0x0F, 0),
                                                OplRegisters::operatorOf(0x21, 0x00, 0xF0, 0x0F, waveform), 0, 0);
    java::ArrayList<FmInstrument> programs;
    for (int i = 0; i < GeneralMidi::PROGRAMS; i++)
    {
        programs.add(FmInstrument("wave", FmInstrument::NO_FIXED_KEY, voice, voice, false, 0.0));
    }
    return FmInstrumentBank(programs, java::ArrayList<FmInstrument>(), 35);
}

int FmSynthesizerTest::crossingsOf(const java::ArrayList<short> &samples, int side)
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

int FmSynthesizerTest::loudestOf(const java::ArrayList<short> &samples, int side)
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

java::ArrayList<short> FmSynthesizerTest::second(FmSynthesizer &synthesizer)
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

TEST_F(FmSynthesizerTest, PlaysAKeyAtItsFrequency)
{
    // Arrange
    FmSynthesizer synthesizer(bankOf(0));

    // Action: the A of 440 Hz, and bent two semitones
    const int silence = loudestOf(second(synthesizer), 0);
    synthesizer.processEvent(MidiEvent::ofChannel(0, MidiEventCommand::NOTE_ON, 0, 69, 127));
    const java::ArrayList<short> note = second(synthesizer);
    synthesizer.processEvent(MidiEvent::ofChannel(0, MidiEventCommand::PITCH_BEND, 0, 127, 127));
    const java::ArrayList<short> bent = second(synthesizer);
    synthesizer.processEvent(MidiEvent::ofChannel(0, MidiEventCommand::NOTE_OFF, 0, 69, 0));
    second(synthesizer);
    const java::ArrayList<short> after = second(synthesizer);

    // Assert
    EXPECT_EQ(0, silence);
    EXPECT_NEAR(440.0, crossingsOf(note, 0), 2.0);
    EXPECT_GT(loudestOf(note, 0), 1000);
    EXPECT_NEAR(493.9, crossingsOf(bent, 0), 2.0);
    EXPECT_EQ(0, loudestOf(after, 0));
}

TEST_F(FmSynthesizerTest, HasTheEightWavesOfTheOpl3)
{
    for (int waveform = 0; waveform < 8; waveform++)
    {
        // Arrange
        FmSynthesizer synthesizer(bankOf(waveform));

        // Action
        synthesizer.processEvent(MidiEvent::ofChannel(0, MidiEventCommand::NOTE_ON, 0, 69, 127));
        const java::ArrayList<short> note = second(synthesizer);

        // Assert: the waves 1, 2, 3 and 5 are never under zero
        const double crossings = waveform == 0 || waveform == 4 || waveform > 5 ? 440.0 : 0.0;
        EXPECT_EQ(waveform, OplRegisters::waveformOf(OplRegisters::operatorOf(0, 0, 0, 0, waveform)));
        EXPECT_GT(loudestOf(note, 0), 1000);
        EXPECT_NEAR(crossings, crossingsOf(note, 0), 2.0);
    }
}

TEST_F(FmSynthesizerTest, ObeysTheControllersOfTheChannel)
{
    // Arrange
    FmSynthesizer synthesizer(bankOf(0));
    synthesizer.processEvent(MidiEvent::ofChannel(0, MidiEventCommand::NOTE_ON, 2, 60, 127));
    const int whole = loudestOf(second(synthesizer), 0);

    // Action
    synthesizer.processEvent(MidiEvent::ofController(0, 2, MidiEventController::PAN, 0));
    second(synthesizer);
    const java::ArrayList<short> left = second(synthesizer);
    synthesizer.processEvent(MidiEvent::ofController(0, 2, MidiEventController::VOLUME, 50));
    second(synthesizer);
    const int softer = loudestOf(second(synthesizer), 0);
    synthesizer.setChannelAudible(2, false);
    second(synthesizer);
    const int muted = loudestOf(second(synthesizer), 0);

    // Assert
    EXPECT_GT(loudestOf(left, 0), whole);
    EXPECT_EQ(0, loudestOf(left, 1));
    EXPECT_TRUE(softer > 0 && softer < loudestOf(left, 0) / 2);
    EXPECT_EQ(0, muted);
}

TEST_F(FmSynthesizerTest, TheRegistersOfAnOperatorComeBack)
{
    // Arrange and action: the factors 11, 13 and 14 of the chip are the ones of 10, 12 and 15
    const FmOperator source = OplRegisters::operatorOf(0xB7, 0x9C, 0xD4, 0xF6, 2);
    const FmOperator repeated = OplRegisters::operatorOf(0x0B, 0, 0, 0, 0);

    // Assert
    EXPECT_TRUE(source.hasTremolo());
    EXPECT_TRUE(source.getWaveform() == FmWaveform::ABSOLUTE_SINE);
    EXPECT_NEAR(21.0, source.getLevel(), 1.0e-9);
    EXPECT_EQ(0xB7, OplRegisters::flagsOf(source));
    EXPECT_EQ(0x9C, OplRegisters::levelsOf(source));
    EXPECT_EQ(0xD4, OplRegisters::attackAndDecayOf(source));
    EXPECT_EQ(0xF6, OplRegisters::sustainAndReleaseOf(source));
    EXPECT_EQ(2, OplRegisters::waveformOf(source));
    EXPECT_EQ(0x0A, OplRegisters::flagsOf(repeated));
}
