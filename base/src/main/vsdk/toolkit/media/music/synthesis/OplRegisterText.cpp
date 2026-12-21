#include "vsdk/toolkit/media/music/synthesis/OplRegisterText.h"

namespace
{

const char *const FACTORS[] = {"0.5", "1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "10", "12", "12", "15", "15"};
const char *const SCALINGS[] = {"the same in every octave", "-3 dB in each octave", "-1.5 dB in each octave",
                                "-6 dB in each octave"};
const char *const WAVEFORMS[] = {"sine",         "half sine",           "absolute sine",
                                 "quarter sine", "double sine",         "double absolute sine",
                                 "square",       "logarithmic sawtooth"};
constexpr int HUNDREDTHS_OF_LEVEL = 75;

} // namespace

OplRegisterText::OplRegisterText()
{
}

java::String OplRegisterText::withByte(int value, const java::String &text)
{
    return java::String::format("0x%02X", value & 0xFF) + ": " + text;
}

java::String OplRegisterText::describeFlags(int flags)
{
    return java::String("factor ") + FACTORS[flags & 0x0F] + ((flags & 0x20) != 0 ? ", held" : ", not held") +
           ((flags & 0x80) != 0 ? ", tremolo" : "") + ((flags & 0x40) != 0 ? ", vibrato" : "") +
           ((flags & 0x10) != 0 ? ", rates by pitch" : "");
}

java::String OplRegisterText::describeAttackAndDecay(int attackAndDecay)
{
    return java::String("attack ") + java::String::valueOf((attackAndDecay >> 4) & 0x0F) + ", decay " +
           java::String::valueOf(attackAndDecay & 0x0F);
}

java::String OplRegisterText::describeSustainAndRelease(int sustainAndRelease)
{
    const int sustain = (sustainAndRelease >> 4) & 0x0F;
    return java::String("sustain ") + (sustain == 0 ? "" : "-") +
           java::String::valueOf(sustain == 0x0F ? 93 : 3 * sustain) + " dB, release " +
           java::String::valueOf(sustainAndRelease & 0x0F);
}

java::String OplRegisterText::describeWaveform(int waveform)
{
    return WAVEFORMS[waveform & 0x07];
}

java::String OplRegisterText::describeScaling(int levels)
{
    return SCALINGS[(levels >> 6) & 0x03];
}

java::String OplRegisterText::describeLevel(int levels)
{
    const int hundredths = (levels & 0x3F) * HUNDREDTHS_OF_LEVEL;
    if (hundredths == 0)
    {
        return "0 dB";
    }
    const int rest = hundredths % 100;
    java::String text = java::String("-") + java::String::valueOf(hundredths / 100);
    if (rest != 0)
    {
        text = text + "." + (rest == 50 ? java::String("5") : java::String::valueOf(rest));
    }
    return text + " dB";
}

java::String OplRegisterText::describeConnection(int connection)
{
    return java::String((connection & 0x01) != 0 ? "both operators heard" : "the modulator moves the carrier") +
           ", feedback " + java::String::valueOf((connection >> 1) & 0x07);
}
