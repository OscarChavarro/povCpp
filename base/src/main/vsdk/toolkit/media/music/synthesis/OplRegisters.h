#ifndef __VSDK_OPL_REGISTERS__
#define __VSDK_OPL_REGISTERS__

class FmOperator;
class FmVoice;

/**
Converts the registers of the chips of the OPL family (YM3812 and YMF262) to the
operators and the voices of FM synthesis, and back. The formats of instruments of
many games keep these bytes as they are, and an emulator of the chip takes them.

C++ port of Java's `vsdk.toolkit.media.music.synthesis.OplRegisters`.
*/
class OplRegisters
{
  private:
    OplRegisters();

    /**
    The first place of a table with the value nearest to one
    */
    static int indexOf(const double *table, int length, double value);

  public:
    /**
    An operator from its five registers
    @param flags the one at 0x20: tremolo, vibrato, whether it is held, whether the pitch scales its rates, its factor
    @param levels the one at 0x40: the scaling of the level and the level
    @param attackAndDecay the one at 0x60
    @param sustainAndRelease the one at 0x80
    @param waveform the one at 0xE0: 3 bits, of which the YM3812 has only the low 2 ones
    */
    static FmOperator operatorOf(int flags, int levels, int attackAndDecay, int sustainAndRelease, int waveform);

    /**
    A voice from its operators and its register at 0xC0: the feedback and whether it is additive
    */
    static FmVoice voiceOf(const FmOperator &modulator, const FmOperator &carrier, int connection, int keyOffset);

    /**
    The register at 0x20 of an operator
    */
    static int flagsOf(const FmOperator &source);

    /**
    The register at 0x40 of an operator
    */
    static int levelsOf(const FmOperator &source);

    /**
    The register at 0x60 of an operator
    */
    static int attackAndDecayOf(const FmOperator &source);

    /**
    The register at 0x80 of an operator
    */
    static int sustainAndReleaseOf(const FmOperator &source);

    /**
    The register at 0xE0 of an operator
    */
    static int waveformOf(const FmOperator &source);

    /**
    The register at 0xC0 of a voice
    */
    static int connectionOf(const FmVoice &voice);
};

#endif
