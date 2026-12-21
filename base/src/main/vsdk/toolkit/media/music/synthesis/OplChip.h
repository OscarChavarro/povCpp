#ifndef __VSDK_OPL_CHIP__
#define __VSDK_OPL_CHIP__

#include "vsdk/toolkit/media/music/synthesis/OplOperator.h"

/**
A chip of the OPL family made by software, the one of the Adlib and Sound Blaster cards: the program writes its
registers, and it gives its samples at its own rate. It is a YMF262 (OPL3), with 18 channels, 8 waves and two sides, or,
while the bit NEW of the register 0x105 is 0, a YM3812 (OPL2), with the first 9 channels, 4 waves and one side.

It computes with the integers of the chip: the logarithms of the waves, the phases, the steps of the envelopes, and the
clocks of the tremolo and the vibrato. It leaves out what the music of the games that use instruments of two operators
does not need: the channels of four operators of the OPL3, the five sounds of percussion of the register 0xBD, the
timers, and the speech mode.

The registers of the second half of the channels are the ones of the first half plus 0x100.

C++ port of Java's `vsdk.toolkit.media.music.synthesis.OplChip`.
*/
class OplChip
{
  public:
    /// The samples of a second: the clock of 14.31818 MHz of the cards divided by 288
    static constexpr int SAMPLE_RATE = 49716;
    static constexpr int CHANNELS = 18;
    /// The channels of each half of the registers
    static constexpr int CHANNELS_OF_HALF = 9;
    static constexpr int SECOND_HALF = 0x100;
    /// The first register of the operators: flags, levels, rates and waves
    static constexpr int FLAGS = 0x20;
    static constexpr int LEVELS = 0x40;
    static constexpr int ATTACK_AND_DECAY = 0x60;
    static constexpr int SUSTAIN_AND_RELEASE = 0x80;
    static constexpr int WAVEFORM = 0xE0;
    /// The first register of the channels: the low bits of the frequency, then the key, the octave and the high bits,
    /// and the feedback, the connection and the sides
    static constexpr int FREQUENCY = 0xA0;
    static constexpr int KEY_AND_BLOCK = 0xB0;
    static constexpr int CONNECTION = 0xC0;
    /// The registers of the whole chip
    static constexpr int TEST = 0x01;
    static constexpr int KEYBOARD_SPLIT = 0x08;
    static constexpr int DEPTHS = 0xBD;
    static constexpr int NEW_MODE = 0x105;
    // Their bits
    static constexpr int CHOOSES_WAVEFORMS = 0x20;
    static constexpr int SPLITS_BY_SECOND_BIT = 0x40;
    static constexpr int DEEP_TREMOLO = 0x80;
    static constexpr int DEEP_VIBRATO = 0x40;
    static constexpr int PRESSED = 0x20;
    static constexpr int LEFT = 0x10;
    static constexpr int RIGHT = 0x20;

  private:
    OplOperator modulators[CHANNELS];
    OplOperator carriers[CHANNELS];
    int frequencies[CHANNELS];
    int blocks[CHANNELS];
    int feedbacks[CHANNELS];
    bool added[CHANNELS];
    bool atLeft[CHANNELS];
    bool atRight[CHANNELS];
    /// The waves as they were written, because the mode changes which ones there are
    int waveforms[2 * CHANNELS];
    bool opl3;
    bool choosesWaveforms;
    bool splitsBySecondBit;
    bool deepTremolo;
    bool deepVibrato;
    int clock;
    int left;
    int right;

    void writeChannel(int first, int channel, int value);

    void writeOperator(int first, int place, int firstChannel, int value);

    /**
    The OPL2 has the first 4 waves, when its register TEST lets the program choose them
    */
    void chooseWaveforms();

    void changePitch(int channel);

  public:
    OplChip();

    /**
    Silence, with every register at 0
    */
    void reset();

    /**
    The register of an operator of a channel
    @param first FLAGS, LEVELS, ATTACK_AND_DECAY, SUSTAIN_AND_RELEASE or WAVEFORM
    */
    static int operatorRegisterOf(int first, int channel, bool carrier);

    /**
    The register of a channel
    @param first FREQUENCY, KEY_AND_BLOCK or CONNECTION
    */
    static int channelRegisterOf(int first, int channel);

    /**
    Writes one of its registers; the ones of what it leaves out do nothing
    @param address from 0 to 0x1FF
    */
    void write(int address, int value);

    /**
    Makes the next sample of both sides, the ones of `getLeft` and `getRight`
    */
    void advance();

    /**
    Whether it is a YMF262, as the bit NEW says, and not a YM3812
    */
    bool isOpl3() const;

    /**
    Whether both operators of a channel ended their notes: as in the chip, its
    samples are then 0 and -1
    */
    bool isSilent(int channel) const;

    /**
    The sample at the left, the sum of its channels: a channel alone goes from -8170 to 8168, and all of them may be out
    of 16 bits
    */
    int getLeft() const;

    int getRight() const;
};

inline bool OplChip::isOpl3() const
{
    return opl3;
}

inline int OplChip::getLeft() const
{
    return left;
}

inline int OplChip::getRight() const
{
    return right;
}

#endif
