#include "java/lang/System.h"
#include "vsdk/toolkit/media/sound/SilentPcmSoundOutput.h"

SilentPcmSoundOutput::SilentPcmSoundOutput(double inDuration)
    : duration(inDuration), started(false), firstPosition(0.0), startTime(0.0)
{
}

double SilentPcmSoundOutput::now() const
{
    return static_cast<double>(java::System::currentTimeMillis()) / 1000.0;
}

bool SilentPcmSoundOutput::start(double seconds)
{
    firstPosition = seconds;
    startTime = now();
    started = true;
    return true;
}

void SilentPcmSoundOutput::stop()
{
    started = false;
}

bool SilentPcmSoundOutput::isPlaying() const
{
    return started && getPosition() < duration;
}

double SilentPcmSoundOutput::getPosition() const
{
    return firstPosition + now() - startTime;
}

void SilentPcmSoundOutput::dispose()
{
    stop();
}
