#ifndef __VSDK_SAMPLED_INSTRUMENT_SECTION__
#define __VSDK_SAMPLED_INSTRUMENT_SECTION__

/**
The sections of a `SampledInstrument` that a `SampledInstrumentPart` names

C++ port of Java's `vsdk.toolkit.media.music.synthesis.SampledInstrumentSection`.
*/
enum class SampledInstrumentSection
{
    INSTRUMENT,
    /// A sound of the instrument, with all that it has
    REGION,
    /// The pitch that was recorded
    ROOT,
    SAMPLES,
    RATE,
    LOOP,
    ENVELOPE,
    TREMOLO,
    VIBRATO,
    /// The keys that play the region
    KEYS,
    SCALE,
    BALANCE
};

#endif
