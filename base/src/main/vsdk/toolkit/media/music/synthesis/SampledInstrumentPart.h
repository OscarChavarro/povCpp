#ifndef __VSDK_SAMPLED_INSTRUMENT_PART__
#define __VSDK_SAMPLED_INSTRUMENT_PART__

#include "vsdk/toolkit/media/music/synthesis/SampledInstrumentSection.h"

/**
A part of a `SampledInstrument` that the user points to: the instrument, one of its regions or something of a region

C++ port of Java's `vsdk.toolkit.media.music.synthesis.SampledInstrumentPart`.
*/
class SampledInstrumentPart
{
  public:
    static constexpr int NONE = -1;

  private:
    SampledInstrumentSection section;
    int region;

  public:
    /**
    @param inRegion the index of the region, or NONE for the whole instrument
    */
    SampledInstrumentPart(SampledInstrumentSection inSection, int inRegion);

    static SampledInstrumentPart ofInstrument();

    /**
    The part of a number of `getNumber`
    */
    static SampledInstrumentPart ofNumber(int number);

    /**
    A number for each part, which is 0 for the whole instrument
    */
    int getNumber() const;

    SampledInstrumentSection getSection() const;

    int getRegion() const;

    bool isSameAs(const SampledInstrumentPart &other) const;
};

inline SampledInstrumentSection SampledInstrumentPart::getSection() const
{
    return section;
}

inline int SampledInstrumentPart::getRegion() const
{
    return region;
}

#endif
