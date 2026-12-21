#include "java/lang/Math.h"
#include "vsdk/toolkit/media/music/synthesis/FmOperator.h"
#include "vsdk/toolkit/media/music/synthesis/FmSynthesizer.h"
#include "vsdk/toolkit/media/music/synthesis/FmSynthesizerOperator.h"
#include "vsdk/toolkit/media/music/synthesis/FmVoice.h"
#include "vsdk/toolkit/media/music/synthesis/OplChip.h"
#include "vsdk/toolkit/media/music/synthesis/OplRegisters.h"
#include "vsdk/toolkit/media/music/synthesis/OplSynthesizerVoice.h"

namespace
{

/// The decibels of each step of the level of an operator, and its last step
constexpr double LEVEL_STEP = 0.75;
constexpr int LAST_LEVEL = 0x3F;
constexpr int SCALING = 0xC0;
constexpr int FASTEST_RELEASE = 0x0F;
constexpr int LAST_FREQUENCY = 1023;
constexpr int LAST_BLOCK = 7;
/// The bits of the phase of the chip, with the ones that a block moves
constexpr double PHASE = 1048576.0;
/// A channel of the chip is at one side or at both: the pans from which the driver of Doom leaves one
constexpr int LAST_LEFT_PAN = 48;
constexpr int FIRST_RIGHT_PAN = 96;

} // namespace

OplSynthesizerVoice::OplSynthesizerVoice(OplChip &inChip, int inPlace)
    : chip(inChip), place(inPlace), data(), pitch(0.0), blockAndFrequency(0), connection(0), sides(0), loss(0),
      heard(true)
{
}

void OplSynthesizerVoice::start(const FmVoice &inData, double inPitch, double bend)
{
    data = inData;
    pitch = inPitch;
    // The chip starts a note only when its key goes down
    writeToChannel(OplChip::KEY_AND_BLOCK, blockAndFrequency);
    writeOperator(data.getModulator(), false);
    writeOperator(data.getCarrier(), true);
    connection = OplRegisters::connectionOf(data);
    writePitch(bend, OplChip::PRESSED);
}

void OplSynthesizerVoice::writeOperator(const FmOperator &source, bool carrier)
{
    writeToOperator(OplChip::FLAGS, carrier, OplRegisters::flagsOf(source));
    writeToOperator(OplChip::LEVELS, carrier, OplRegisters::levelsOf(source));
    writeToOperator(OplChip::ATTACK_AND_DECAY, carrier, OplRegisters::attackAndDecayOf(source));
    writeToOperator(OplChip::SUSTAIN_AND_RELEASE, carrier, OplRegisters::sustainAndReleaseOf(source));
    writeToOperator(OplChip::WAVEFORM, carrier, OplRegisters::waveformOf(source));
}

void OplSynthesizerVoice::releaseSound()
{
    writeToChannel(OplChip::KEY_AND_BLOCK, blockAndFrequency);
}

void OplSynthesizerVoice::silence()
{
    writeToOperator(OplChip::SUSTAIN_AND_RELEASE, false, FASTEST_RELEASE);
    writeToOperator(OplChip::SUSTAIN_AND_RELEASE, true, FASTEST_RELEASE);
    releaseSound();
}

bool OplSynthesizerVoice::isActive() const
{
    return !chip.isSilent(place);
}

void OplSynthesizerVoice::setBend(double bend)
{
    writePitch(bend, isReleased() ? 0 : OplChip::PRESSED);
}

void OplSynthesizerVoice::writePitch(double bend, int key)
{
    const double steps = FmSynthesizer::frequencyOf(pitch + bend) * PHASE / OplChip::SAMPLE_RATE;
    int block = 0;
    while (block < LAST_BLOCK && java::Math::round(steps / (1 << block)) > LAST_FREQUENCY)
    {
        block++;
    }
    const int frequency = java::Math::min(LAST_FREQUENCY, static_cast<int>(java::Math::round(steps / (1 << block))));
    blockAndFrequency = (block << 2) | (frequency >> 8);
    writeToChannel(OplChip::FREQUENCY, frequency & 0xFF);
    writeToChannel(OplChip::KEY_AND_BLOCK, blockAndFrequency | key);
}

void OplSynthesizerVoice::setLoss(double decibels)
{
    loss = java::Math::min(LAST_LEVEL, static_cast<int>(java::Math::round(decibels / LEVEL_STEP)));
    writeLevels();
    // The last level of the chip is not the silence
    heard = decibels < FmSynthesizerOperator::SILENCE;
    writeSides();
}

void OplSynthesizerVoice::writeLevels()
{
    const int steps = sides != 0 || chip.isOpl3() ? loss : LAST_LEVEL;
    const int carrierLevels = OplRegisters::levelsOf(data.getCarrier());
    writeToOperator(OplChip::LEVELS, true,
                    (carrierLevels & SCALING) | java::Math::min(LAST_LEVEL, (carrierLevels & LAST_LEVEL) + steps));
    if (data.isAdditive())
    {
        const int modulatorLevels = OplRegisters::levelsOf(data.getModulator());
        writeToOperator(OplChip::LEVELS, false,
                        (modulatorLevels & SCALING) | java::Math::max(modulatorLevels & LAST_LEVEL, steps));
    }
}

void OplSynthesizerVoice::setPlace(int pan, bool audible)
{
    sides = 0;
    if (audible)
    {
        sides |= pan < FIRST_RIGHT_PAN ? OplChip::LEFT : 0;
        sides |= pan > LAST_LEFT_PAN ? OplChip::RIGHT : 0;
    }
    if (!chip.isOpl3())
    {
        writeLevels();
    }
    writeSides();
}

void OplSynthesizerVoice::writeSides()
{
    writeToChannel(OplChip::CONNECTION, connection | (heard ? sides : 0));
}

void OplSynthesizerVoice::writeToChannel(int first, int value)
{
    chip.write(OplChip::channelRegisterOf(first, place), value);
}

void OplSynthesizerVoice::writeToOperator(int first, bool carrier, int value)
{
    chip.write(OplChip::operatorRegisterOf(first, place, carrier), value);
}
