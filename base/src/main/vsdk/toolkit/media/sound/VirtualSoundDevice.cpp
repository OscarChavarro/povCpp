#include "vsdk/toolkit/media/sound/VirtualSoundDevice.h"

VirtualSoundDevice::VirtualSoundDevice(SoundMixer &inMixer)
    : mixer(inMixer), source(nullptr), sampleRate(0), framesPerPeriod(0), volume(SoundMixer::MAX_VOLUME)
{
}

VirtualSoundDevice::~VirtualSoundDevice()
{
    VirtualSoundDevice::close();
}

void VirtualSoundDevice::setVolume(int inVolume)
{
    mixer.lock();
    volume = inVolume;
    mixer.unlock();
}

bool VirtualSoundDevice::open(int, int channels, int, SoundSource *inSource)
{
    close();
    if (!mixer.isOpen() || channels != SoundMixer::STEREO)
    {
        return false;
    }
    sampleRate = mixer.getSampleRate();
    framesPerPeriod = mixer.getFramesPerPeriod();
    source = inSource;
    mixer.addEffect(this);
    return true;
}

void VirtualSoundDevice::close()
{
    if (source != nullptr)
    {
        mixer.removeEffect(this);
        source = nullptr;
    }
}

bool VirtualSoundDevice::isOpen() const
{
    return source != nullptr;
}

int VirtualSoundDevice::getSampleRate() const
{
    return sampleRate;
}

int VirtualSoundDevice::getChannels() const
{
    return SoundMixer::STEREO;
}

int VirtualSoundDevice::getFramesPerPeriod() const
{
    return framesPerPeriod;
}

void VirtualSoundDevice::fill(short *samples, int frames)
{
    source->fill(samples, frames);
    SoundMixer::scale(samples, frames * SoundMixer::STEREO, volume);
}

bool VirtualSoundDevice::isLive() const
{
    return true;
}
