#include "vsdk/toolkit/media/music/synthesis/FmInstrument.h"

constexpr int FmInstrument::NO_FIXED_KEY;

FmInstrument::FmInstrument()
    : name(), fixedKey(NO_FIXED_KEY), firstVoice(), secondVoice(), doubleVoice(false), detune(0.0)
{
}

FmInstrument::FmInstrument(const java::String &inName, int inFixedKey, const FmVoice &inFirstVoice,
                           const FmVoice &inSecondVoice, bool inDoubleVoice, double inDetune)
    : name(inName), fixedKey(inFixedKey), firstVoice(inFirstVoice), secondVoice(inSecondVoice),
      doubleVoice(inDoubleVoice), detune(inDetune)
{
}

bool FmInstrument::hasFixedKey() const
{
    return fixedKey != NO_FIXED_KEY;
}
