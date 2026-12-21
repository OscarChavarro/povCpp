#include "vsdk/toolkit/io/music/doom/MusHeader.h"

constexpr int MusHeader::PERCUSSION_OFFSET;
constexpr int MusHeader::FIRST_PERCUSSION_INSTRUMENT;

MusHeader::MusHeader(int inScoreLength, int inScoreStart, int inPrimaryChannels, int inSecondaryChannels,
                     const java::ArrayList<int> &inInstruments)
    : scoreLength(inScoreLength), scoreStart(inScoreStart), primaryChannels(inPrimaryChannels),
      secondaryChannels(inSecondaryChannels), instruments(inInstruments)
{
}

int MusHeader::getInstrumentCount() const
{
    return static_cast<int>(instruments.size());
}

int MusHeader::getInstrument(int index) const
{
    return instruments.get(index);
}
