#include "vsdk/toolkit/media/music/synthesis/SampledInstrumentPart.h"
#include "vsdk/toolkit/media/music/synthesis/SampledInstrumentSection.h"

namespace
{

constexpr int SECTIONS = static_cast<int>(SampledInstrumentSection::BALANCE) + 1;

} // namespace

constexpr int SampledInstrumentPart::NONE;

SampledInstrumentPart::SampledInstrumentPart(SampledInstrumentSection inSection, int inRegion)
    : section(inSection), region(inRegion)
{
}

SampledInstrumentPart SampledInstrumentPart::ofInstrument()
{
    return SampledInstrumentPart(SampledInstrumentSection::INSTRUMENT, NONE);
}

SampledInstrumentPart SampledInstrumentPart::ofNumber(int number)
{
    return SampledInstrumentPart(static_cast<SampledInstrumentSection>(number % SECTIONS), number / SECTIONS - 1);
}

int SampledInstrumentPart::getNumber() const
{
    return (region + 1) * SECTIONS + static_cast<int>(section);
}

bool SampledInstrumentPart::isSameAs(const SampledInstrumentPart &other) const
{
    return section == other.section && region == other.region;
}
