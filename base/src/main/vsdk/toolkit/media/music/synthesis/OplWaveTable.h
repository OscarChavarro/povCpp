#ifndef __VSDK_OPL_WAVE_TABLE__
#define __VSDK_OPL_WAVE_TABLE__

/**
The waves of the operators of an `OplChip`, as the chips of the OPL family compute them: they have no multiplier, so
they add logarithms. A table has the logarithm of a quarter of a sine, and another one turns the sum of it and of the
attenuation back into a sample.

Both tables are the ones of the chip, which are these functions rounded.

C++ port of Java's `vsdk.toolkit.media.music.synthesis.OplWaveTable`.
C++ port note: the tables are computed the first time that they are used.
*/
class OplWaveTable
{
  public:
    /// The steps of the phase in a period
    static constexpr int PERIOD = 1024;

  private:
    static constexpr int HALF = 512;
    static constexpr int QUARTER = 256;
    /// The steps of the logarithm for each time that the sample halves
    static constexpr int OCTAVE = 256;

    int sines[QUARTER];
    int powers[OCTAVE];

    OplWaveTable();

    static const OplWaveTable &getTable();

    /**
    The logarithm of the sine, without its sign
    */
    int sineOf(int step) const;

    /**
    The same at twice the speed, where the chip has one of each two steps of the table, the same ones up and down
    */
    int doubleSineOf(int step) const;

  public:
    /**
    A sample of a wave, from -4085 to 4084
    @param waveform the 3 bits of the register 0xE0
    @param phase in steps of a period, of which the whole periods are left out
    @param attenuation in steps of 0.1875 dB
    */
    static int sampleOf(int waveform, int phase, int attenuation);
};

#endif
