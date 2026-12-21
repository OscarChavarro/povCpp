#include "java/lang/Math.h"
#include "vsdk/toolkit/media/music/synthesis/SampledInstrument.h"

SampledInstrument::SampledInstrument(const java::String &inName, const java::ArrayList<SampledRegion> &inRegions)
    : name(inName), regions(inRegions)
{
}

int SampledInstrument::getRegionCount() const
{
    return static_cast<int>(regions.size());
}

const SampledRegion &SampledInstrument::getRegion(int index) const
{
    return regions.get(index);
}

const SampledRegion &SampledInstrument::getRegionOfKey(int key) const
{
    return regions.get(getRegionIndexOfKey(key));
}

int SampledInstrument::getRegionIndexOfKey(int key) const
{
    int nearest = 0;
    for (int i = 0; i < getRegionCount(); i++)
    {
        const SampledRegion &region = regions.get(i);
        if (key >= region.getLowPitch() && key <= region.getHighPitch())
        {
            return i;
        }
        if (java::Math::abs(region.getRootPitch() - key) <
            java::Math::abs(regions.get(nearest).getRootPitch() - key))
        {
            nearest = i;
        }
    }
    return nearest;
}
