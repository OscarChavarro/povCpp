#ifndef __VSDK_FM_WAVEFORM__
#define __VSDK_FM_WAVEFORM__

/**
The wave of an `FmOperator`: the first four ones are of every chip of the OPL
family, and the others of the YMF262 (OPL3)

C++ port of Java's `vsdk.toolkit.media.music.synthesis.FmWaveform`.
*/
enum class FmWaveform
{
    SINE,
    /// Its first half, and silence
    HALF_SINE,
    /// Both halves over zero
    ABSOLUTE_SINE,
    /// Only the first quarter of each half, over zero
    QUARTER_SINE,
    /// A sine of twice its frequency in the first half, and silence
    DOUBLE_SINE,
    /// DOUBLE_SINE over zero
    DOUBLE_ABSOLUTE_SINE,
    /// The maximum, and then the minimum
    SQUARE,
    /// It falls from the maximum to zero, and then from zero to the minimum, as a logarithm
    LOGARITHMIC_SAWTOOTH
};

#endif
