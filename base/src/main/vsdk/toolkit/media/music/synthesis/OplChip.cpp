#include "java/lang/Math.h"
#include "vsdk/toolkit/media/music/synthesis/OplChip.h"
#include "vsdk/toolkit/media/music/synthesis/OplOperator.h"

namespace
{

/// The samples of each step of the tremolo and of the vibrato, and the steps of the tremolo
constexpr int TREMOLO_STEP = 64;
constexpr int TREMOLO_STEPS = 210;
constexpr int VIBRATO_STEP = 1024;
/// The samples after which the clocks of the tremolo, of the vibrato and of the slowest rate start again together
constexpr int CLOCK_PERIOD = 1720320;
/// The operators in each group of registers: three modulators and their carriers
constexpr int OPERATORS_OF_GROUP = 6;
constexpr int REGISTERS_OF_GROUP = 8;
/// The attenuation of 6 dB for each octave at the highest block, for the 4 high bits of the frequency
const int PITCH_LOSSES[] = {0, 32, 40, 45, 48, 51, 53, 55, 56, 58, 59, 60, 61, 62, 63, 64};

} // namespace

constexpr int OplChip::SAMPLE_RATE;
constexpr int OplChip::CHANNELS;
constexpr int OplChip::CHANNELS_OF_HALF;
constexpr int OplChip::SECOND_HALF;
constexpr int OplChip::FLAGS;
constexpr int OplChip::LEVELS;
constexpr int OplChip::ATTACK_AND_DECAY;
constexpr int OplChip::SUSTAIN_AND_RELEASE;
constexpr int OplChip::WAVEFORM;
constexpr int OplChip::FREQUENCY;
constexpr int OplChip::KEY_AND_BLOCK;
constexpr int OplChip::CONNECTION;
constexpr int OplChip::TEST;
constexpr int OplChip::KEYBOARD_SPLIT;
constexpr int OplChip::DEPTHS;
constexpr int OplChip::NEW_MODE;
constexpr int OplChip::CHOOSES_WAVEFORMS;
constexpr int OplChip::SPLITS_BY_SECOND_BIT;
constexpr int OplChip::DEEP_TREMOLO;
constexpr int OplChip::DEEP_VIBRATO;
constexpr int OplChip::PRESSED;
constexpr int OplChip::LEFT;
constexpr int OplChip::RIGHT;

OplChip::OplChip()
    : modulators(), carriers(), frequencies(), blocks(), feedbacks(), added(), atLeft(), atRight(), waveforms(),
      opl3(false), choosesWaveforms(false), splitsBySecondBit(false), deepTremolo(false), deepVibrato(false), clock(0),
      left(0), right(0)
{
    reset();
}

void OplChip::reset()
{
    for (int i = 0; i < CHANNELS; i++)
    {
        modulators[i].reset();
        carriers[i].reset();
        frequencies[i] = 0;
        blocks[i] = 0;
        feedbacks[i] = 0;
        added[i] = false;
        atLeft[i] = false;
        atRight[i] = false;
        waveforms[2 * i] = 0;
        waveforms[2 * i + 1] = 0;
    }
    opl3 = false;
    choosesWaveforms = false;
    splitsBySecondBit = false;
    deepTremolo = false;
    deepVibrato = false;
    clock = 0;
    left = 0;
    right = 0;
}

int OplChip::operatorRegisterOf(int first, int channel, bool carrier)
{
    const int place = channel % CHANNELS_OF_HALF;
    return channelRegisterOf(first, channel) - place + place / 3 * REGISTERS_OF_GROUP + place % 3 +
           (carrier ? OPERATORS_OF_GROUP / 2 : 0);
}

int OplChip::channelRegisterOf(int first, int channel)
{
    return (channel < CHANNELS_OF_HALF ? 0 : SECOND_HALF) + first + channel % CHANNELS_OF_HALF;
}

void OplChip::write(int address, int value)
{
    const int half = address & SECOND_HALF;
    const int low = address & 0xFF;
    if (address == NEW_MODE)
    {
        opl3 = (value & 1) != 0;
        chooseWaveforms();
    }
    else if (low == DEPTHS && half == 0)
    {
        deepTremolo = (value & DEEP_TREMOLO) != 0;
        deepVibrato = (value & DEEP_VIBRATO) != 0;
    }
    else if (low >= FREQUENCY && low < WAVEFORM)
    {
        const int place = low & 0x0F;
        if (place < CHANNELS_OF_HALF)
        {
            writeChannel(low & 0xF0, place + (half == 0 ? 0 : CHANNELS_OF_HALF), value);
        }
    }
    else if (low >= FLAGS)
    {
        writeOperator(low & 0xE0, low & 0x1F, half == 0 ? 0 : CHANNELS_OF_HALF, value);
    }
    else if (address == TEST)
    {
        choosesWaveforms = (value & CHOOSES_WAVEFORMS) != 0;
        chooseWaveforms();
    }
    else if (address == KEYBOARD_SPLIT)
    {
        splitsBySecondBit = (value & SPLITS_BY_SECOND_BIT) != 0;
        for (int i = 0; i < CHANNELS; i++)
        {
            changePitch(i);
        }
    }
}

void OplChip::writeChannel(int first, int channel, int value)
{
    switch (first)
    {
    case FREQUENCY:
        frequencies[channel] = (frequencies[channel] & 0x300) | (value & 0xFF);
        changePitch(channel);
        break;
    case KEY_AND_BLOCK:
        frequencies[channel] = (frequencies[channel] & 0xFF) | ((value & 3) << 8);
        blocks[channel] = (value >> 2) & 7;
        changePitch(channel);
        if ((value & PRESSED) != 0)
        {
            modulators[channel].press();
            carriers[channel].press();
        }
        else
        {
            modulators[channel].release();
            carriers[channel].release();
        }
        break;
    case CONNECTION:
        added[channel] = (value & 1) != 0;
        feedbacks[channel] = (value >> 1) & 7;
        atLeft[channel] = (value & LEFT) != 0;
        atRight[channel] = (value & RIGHT) != 0;
        break;
    default:
        break;
    }
}

void OplChip::writeOperator(int first, int place, int firstChannel, int value)
{
    const int group = place / REGISTERS_OF_GROUP;
    const int inGroup = place % REGISTERS_OF_GROUP;
    if (group > 2 || inGroup >= OPERATORS_OF_GROUP)
    {
        return;
    }
    const int channel = firstChannel + 3 * group + inGroup % 3;
    const bool carrier = inGroup >= 3;
    OplOperator &data = carrier ? carriers[channel] : modulators[channel];
    switch (first)
    {
    case FLAGS:
        data.writeFlags(value);
        break;
    case LEVELS:
        data.writeLevels(value);
        break;
    case ATTACK_AND_DECAY:
        data.writeAttackAndDecay(value);
        break;
    case SUSTAIN_AND_RELEASE:
        data.writeSustainAndRelease(value);
        break;
    default:
        waveforms[2 * channel + (carrier ? 1 : 0)] = value & 7;
        chooseWaveforms();
        break;
    }
}

void OplChip::chooseWaveforms()
{
    int mask = 7;
    if (!opl3)
    {
        mask = choosesWaveforms ? 3 : 0;
    }
    for (int i = 0; i < CHANNELS; i++)
    {
        modulators[i].writeWaveform(waveforms[2 * i] & mask);
        carriers[i].writeWaveform(waveforms[2 * i + 1] & mask);
    }
}

void OplChip::changePitch(int channel)
{
    const int frequency = frequencies[channel];
    const int block = blocks[channel];
    const int rateOffset = 2 * block + ((frequency >> (splitsBySecondBit ? 8 : 9)) & 1);
    const int loss = java::Math::max(0, 4 * PITCH_LOSSES[frequency >> 6] - 32 * (8 - block));
    modulators[channel].setPitch(frequency, block, rateOffset, loss);
    carriers[channel].setPitch(frequency, block, rateOffset, loss);
}

void OplChip::advance()
{
    const int tremoloStep = clock / TREMOLO_STEP % TREMOLO_STEPS;
    const int tremolo = java::Math::min(tremoloStep, TREMOLO_STEPS - tremoloStep) >> (deepTremolo ? 2 : 4);
    const int vibratoStep = (clock / VIBRATO_STEP) & 7;
    const int channels = opl3 ? CHANNELS : CHANNELS_OF_HALF;
    left = 0;
    right = 0;
    for (int i = 0; i < channels; i++)
    {
        OplOperator &modulator = modulators[i];
        OplOperator &carrier = carriers[i];
        modulator.advance(modulator.getFeedback(feedbacks[i]), clock, tremolo, vibratoStep, deepVibrato);
        carrier.advance(added[i] ? 0 : modulator.getSample(), clock, tremolo, vibratoStep, deepVibrato);
        const int sample = carrier.getSample() + (added[i] ? modulator.getSample() : 0);
        left += atLeft[i] || !opl3 ? sample : 0;
        right += atRight[i] || !opl3 ? sample : 0;
    }
    clock = (clock + 1) % CLOCK_PERIOD;
}

bool OplChip::isSilent(int channel) const
{
    return modulators[channel].isOff() && carriers[channel].isOff();
}
