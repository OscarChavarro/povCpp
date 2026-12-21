#include "vsdk/toolkit/media/sound/Audio.h"

double Audio::getDuration() const
{
    return getSampleRate() > 0 ? static_cast<double>(getFrameCount()) / getSampleRate() : 0.0;
}

java::String Audio::nameOfChannels(int channels)
{
    switch (channels)
    {
    case 1:
        return "mono";
    case 2:
        return "stereo";
    default:
        return java::String::valueOf(channels) + " channels";
    }
}
