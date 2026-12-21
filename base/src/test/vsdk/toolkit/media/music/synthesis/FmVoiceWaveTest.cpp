#include <gtest/gtest.h>

#include "java/lang/Math.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/media/music/synthesis/FmEnvelopeCurve.h"
#include "vsdk/toolkit/media/music/synthesis/FmInstrument.h"
#include "vsdk/toolkit/media/music/synthesis/FmOperator.h"
#include "vsdk/toolkit/media/music/synthesis/FmSynthesizer.h"
#include "vsdk/toolkit/media/music/synthesis/FmSynthesizerOperator.h"
#include "vsdk/toolkit/media/music/synthesis/FmVoice.h"
#include "vsdk/toolkit/media/music/synthesis/FmVoiceMonitor.h"
#include "vsdk/toolkit/media/music/synthesis/FmVoiceWave.h"
#include "vsdk/toolkit/media/music/synthesis/OplRegisterText.h"
#include "vsdk/toolkit/media/music/synthesis/OplRegisters.h"

/*
The tests of FmVoiceWave, FmEnvelopeCurve, FmVoiceMonitor and OplRegisterText: what is seen of a voice.
*/

namespace
{

FmVoice voiceOf(int modulatorLevels, int connection)
{
    return OplRegisters::voiceOf(OplRegisters::operatorOf(0x22, modulatorLevels, 0xF0, 0x0F, 0),
                                 OplRegisters::operatorOf(0x21, 0x00, 0xF0, 0x0F, 0), connection, 0);
}

} // namespace

TEST(FmVoiceWaveTest, ShowsWhatTheModulatorDoesToTheCarrier)
{
    // Action: a silent modulator, one that moves the phase, and one that is heard
    const FmVoiceWave still(voiceOf(0, 0), FmSynthesizerOperator::SILENCE, 0.0, 2, 64);
    const FmVoiceWave moved = FmVoiceWave::atTheTop(voiceOf(0, 0), 2, 64);
    const FmVoiceWave added = FmVoiceWave::atTheTop(voiceOf(0, 1), 2, 64);

    // Assert
    EXPECT_EQ(128, still.getSampleCount());
    double difference = 0.0;
    for (int i = 0; i < 128; i++)
    {
        const double sine = java::Math::sin(2.0 * java::Math::PI * i / 64.0);
        const double twice = java::Math::sin(4.0 * java::Math::PI * i / 64.0);
        EXPECT_NEAR(0.0, still.getModulator(i), 1.0e-9);
        EXPECT_NEAR(sine, still.getSound(i), 1.0e-9);
        EXPECT_NEAR(twice, moved.getModulator(i), 1.0e-9);
        EXPECT_NEAR(sine, moved.getCarrier(i), 1.0e-9);
        EXPECT_NEAR(sine + twice, added.getSound(i), 1.0e-9);
        difference = java::Math::max(difference, java::Math::abs(moved.getSound(i) - sine));
    }
    EXPECT_GT(difference, 0.5);
}

TEST(FmVoiceWaveTest, DrawsTheEnvelopeOfANote)
{
    // Arrange: an instant attack, no decay, and a release
    const FmOperator &held = OplRegisters::operatorOf(0x21, 0x10, 0xF0, 0x08, 0);
    const FmOperator &struck = OplRegisters::operatorOf(0x01, 0x00, 0xF6, 0x86, 0);

    // Action
    const FmEnvelopeCurve heldCurve(held, 440.0, 1.0, 1.0, 101);
    const FmEnvelopeCurve struckCurve(struck, 440.0, 1.0, 1.0, 101);

    // Assert: the first one stays at its level until the key is released, and the other one falls before
    EXPECT_EQ(101, heldCurve.getPointCount());
    EXPECT_NEAR(FmSynthesizerOperator::SILENCE, heldCurve.getLoss(0), 1.0e-9);
    EXPECT_NEAR(12.0, heldCurve.getLoss(1), 1.0e-9);
    EXPECT_NEAR(12.0, heldCurve.getLoss(50), 1.0e-9);
    EXPECT_GT(heldCurve.getLoss(60), 12.5);
    EXPECT_NEAR(FmSynthesizerOperator::SILENCE, heldCurve.getLoss(100), 1.0e-9);
    EXPECT_GT(struckCurve.getLoss(49), struckCurve.getLoss(10) + 1.0);
}

TEST(FmVoiceWaveTest, FollowsANoteUntilItIsSilent)
{
    // Arrange
    const FmVoice &voice = voiceOf(0x10, 0);
    const FmInstrument instrument("wave", FmInstrument::NO_FIXED_KEY, voice, voice, false, 0.5);
    FmVoiceMonitor monitor;

    // Action
    monitor.start(instrument, 0, 60);
    monitor.advance(0.1);
    const double modulatorLoss = monitor.getModulatorLoss();
    const double carrierLoss = monitor.getCarrierLoss();
    const bool activeWhilePressed = monitor.isActive();
    monitor.release();
    for (int i = 0; i < 40; i++)
    {
        monitor.advance(0.1);
    }

    // Assert
    EXPECT_TRUE(activeWhilePressed);
    EXPECT_NEAR(12.0, modulatorLoss, 1.0e-9);
    EXPECT_NEAR(0.0, carrierLoss, 1.0e-9);
    EXPECT_NEAR(0.1, monitor.getPressedSeconds(), 1.0e-9);
    EXPECT_FALSE(monitor.isActive());
    EXPECT_NEAR(60.5, FmSynthesizer::pitchOf(instrument, 1, 60), 1.0e-9);
    EXPECT_LT(FmSynthesizer::pitchOf(instrument, 0, 127), 108.0);
}

TEST(FmVoiceWaveTest, TellsWhatTheRegistersSay)
{
    EXPECT_STREQ("0x21: factor 1, held", OplRegisterText::withByte(0x21, OplRegisterText::describeFlags(0x21)).c_str());
    EXPECT_STREQ("factor 0.5, not held, tremolo, vibrato, rates by pitch",
                 OplRegisterText::describeFlags(0xD0).c_str());
    EXPECT_STREQ("attack 15, decay 2", OplRegisterText::describeAttackAndDecay(0xF2).c_str());
    EXPECT_STREQ("sustain -93 dB, release 4", OplRegisterText::describeSustainAndRelease(0xF4).c_str());
    EXPECT_STREQ("sustain 0 dB, release 0", OplRegisterText::describeSustainAndRelease(0x00).c_str());
    EXPECT_STREQ("half sine", OplRegisterText::describeWaveform(1).c_str());
    EXPECT_STREQ("-3 dB in each octave", OplRegisterText::describeScaling(0x40).c_str());
    EXPECT_STREQ("-12.75 dB", OplRegisterText::describeLevel(17).c_str());
    EXPECT_STREQ("-1.5 dB", OplRegisterText::describeLevel(2).c_str());
    EXPECT_STREQ("0 dB", OplRegisterText::describeLevel(0xC0).c_str());
    EXPECT_STREQ("the modulator moves the carrier, feedback 7", OplRegisterText::describeConnection(0x0E).c_str());
    EXPECT_STREQ("both operators heard, feedback 0", OplRegisterText::describeConnection(0x01).c_str());
}
