#include <gtest/gtest.h>

#include "java/lang/String.h"
#include "vsdk/toolkit/gui/viewer/gus/GusPatchElementPath.h"
#include "vsdk/toolkit/media/music/synthesis/SampledInstrumentPart.h"
#include "vsdk/toolkit/media/music/synthesis/SampledInstrumentSection.h"

/*
The tests of GusPatchElementPath and of the numbers of SampledInstrumentPart.
*/

namespace
{

const char *const REGION = "gusPatch.patch.layers.layer[0].regions.region[12]";

bool names(const java::String &path, SampledInstrumentSection section, int region)
{
    return GusPatchElementPath::partOf(path).isSameAs(SampledInstrumentPart(section, region));
}

bool namesInTheRegion(const char *field, SampledInstrumentSection section)
{
    return names(java::String(REGION) + field, section, 12);
}

} // namespace

TEST(GusPatchElementPathTest, FindsThePartOfAPath)
{
    EXPECT_TRUE(namesInTheRegion("", SampledInstrumentSection::REGION));
    EXPECT_TRUE(namesInTheRegion(".name", SampledInstrumentSection::REGION));
    EXPECT_TRUE(namesInTheRegion(".envelope.rates.rate[2]", SampledInstrumentSection::ENVELOPE));
    EXPECT_TRUE(namesInTheRegion(".loopEnd", SampledInstrumentSection::LOOP));
    EXPECT_TRUE(namesInTheRegion(".highFrequency", SampledInstrumentSection::KEYS));
    EXPECT_TRUE(names("gusPatch", SampledInstrumentSection::INSTRUMENT, SampledInstrumentPart::NONE));
    EXPECT_TRUE(names("gusPatch.patch.header.description", SampledInstrumentSection::INSTRUMENT,
                      SampledInstrumentPart::NONE));
    EXPECT_TRUE(names("wad.contents.GENMIDI", SampledInstrumentSection::INSTRUMENT, SampledInstrumentPart::NONE));
}

TEST(GusPatchElementPathTest, ThePathOfAPartIsOfThatPart)
{
    const int last = static_cast<int>(SampledInstrumentSection::BALANCE);
    for (int i = 1; i <= last; i++)
    {
        const SampledInstrumentPart part(static_cast<SampledInstrumentSection>(i), 3);
        EXPECT_TRUE(GusPatchElementPath::partOf(GusPatchElementPath::pathOf(part)).isSameAs(part));
        EXPECT_TRUE(SampledInstrumentPart::ofNumber(part.getNumber()).isSameAs(part));
    }
    EXPECT_STREQ("gusPatch.patch", GusPatchElementPath::pathOf(SampledInstrumentPart::ofInstrument()).c_str());
    EXPECT_EQ(0, SampledInstrumentPart::ofInstrument().getNumber());
}
