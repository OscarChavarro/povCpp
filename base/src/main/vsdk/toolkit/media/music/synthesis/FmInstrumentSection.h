#ifndef __VSDK_FM_INSTRUMENT_SECTION__
#define __VSDK_FM_INSTRUMENT_SECTION__

/**
The sections of an `FmInstrument` that an `FmInstrumentPart` names

C++ port of Java's `vsdk.toolkit.media.music.synthesis.FmInstrumentSection`.
*/
enum class FmInstrumentSection
{
    INSTRUMENT,
    VOICE,
    MODULATOR,
    CARRIER,
    /// How the modulator moves its own phase and the one of the carrier
    FEEDBACK,
    KEY_OFFSET
};

#endif
