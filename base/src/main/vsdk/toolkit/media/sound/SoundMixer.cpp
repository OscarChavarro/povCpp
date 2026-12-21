#include "java/lang/IllegalArgumentException.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/common/concurrent/ReentrantLockGuard.h"
#include "vsdk/toolkit/media/sound/PcmSound.h"
#include "vsdk/toolkit/media/sound/SoundDevice.h"
#include "vsdk/toolkit/media/sound/SoundMixer.h"

constexpr int SoundMixer::CHANNELS;
constexpr int SoundMixer::STEREO;
constexpr int SoundMixer::FULL_PANNING;
constexpr int SoundMixer::MAX_VOLUME;

SoundMixer::Channel::Channel() : sound(nullptr), nextFrame(0), left(FULL_PANNING), right(FULL_PANNING)
{
}

void SoundMixer::Channel::play(const PcmSound *inSound)
{
    if (isPlaying())
    {
        halt();
    }
    sound = inSound->getFrameCount() > 0 ? inSound : nullptr;
    nextFrame = 0;
}

void SoundMixer::Channel::halt()
{
    sound = nullptr;
    setPanning(FULL_PANNING, FULL_PANNING);
}

bool SoundMixer::Channel::isPlaying() const
{
    return sound != nullptr;
}

void SoundMixer::Channel::setPanning(int inLeft, int inRight)
{
    left = inLeft;
    right = inRight;
}

void SoundMixer::Channel::addTo(short *samples, int frames)
{
    const int frameSize = sound->getFrameSize();
    const int count = java::Math::min(sound->getFrameCount() - nextFrame, frames);
    const unsigned char *data = &sound->getData().get(static_cast<long int>(nextFrame) * frameSize);
    // The bytes from a side to the other one: 0 for a mono sound
    const int otherSide = frameSize - 2;
    const bool panned = left != FULL_PANNING || right != FULL_PANNING;
    const float leftFactor = static_cast<float>(left) / 255.0F;
    const float rightFactor = static_cast<float>(right) / 255.0F;
    for (int i = 0; i < count; i++)
    {
        const unsigned char *other = data + otherSide;
        short atLeft = static_cast<short>(data[0] | (data[1] << 8));
        short atRight = static_cast<short>(other[0] | (other[1] << 8));
        if (panned)
        {
            atLeft = static_cast<short>(static_cast<float>(atLeft) * leftFactor);
            atRight = static_cast<short>(static_cast<float>(atRight) * rightFactor);
        }
        samples[2 * i] = saturate(samples[2 * i] + atLeft);
        samples[2 * i + 1] = saturate(samples[2 * i + 1] + atRight);
        data += frameSize;
    }
    nextFrame += count;
    if (nextFrame >= sound->getFrameCount())
    {
        halt();
    }
}

SoundMixer::SoundMixer(SoundDevice *inDevice)
    : device(inDevice), mutex(), openCount(0), channels(), music(nullptr), effects(), effectSamples(), mixedSamples()
{
}

// The device stops asking this source while it is whole
SoundMixer::~SoundMixer()
{
    device->close();
    delete device;
}

bool SoundMixer::open(int sampleRate, int framesPerPeriod)
{
    ReentrantLockGuard guard(mutex);
    if (openCount == 0 && !device->open(sampleRate, STEREO, framesPerPeriod, this))
    {
        return false;
    }
    openCount++;
    return true;
}

void SoundMixer::close()
{
    {
        ReentrantLockGuard guard(mutex);
        if (openCount == 0)
        {
            return;
        }
        openCount--;
        if (openCount > 0)
        {
            return;
        }
    }
    // Without the lock: the thread of the device, which takes it to mix, ends here
    device->close();
    ReentrantLockGuard guard(mutex);
    for (Channel &channel : channels)
    {
        channel.halt();
    }
    music = nullptr;
    effects.clear();
}

bool SoundMixer::isOpen() const
{
    ReentrantLockGuard guard(mutex);
    return openCount > 0;
}

int SoundMixer::getSampleRate() const
{
    return isOpen() ? device->getSampleRate() : 0;
}

int SoundMixer::getFramesPerPeriod() const
{
    return isOpen() ? device->getFramesPerPeriod() : 0;
}

void SoundMixer::playChannel(int channel, const PcmSound &sound)
{
    if (sound.getBitsPerSample() != 16 || sound.getChannels() < 1 || sound.getChannels() > STEREO)
    {
        throw java::IllegalArgumentException("SoundMixer: a sound has to be of 16 bits, mono or stereo");
    }
    ReentrantLockGuard guard(mutex);
    channels[channel].play(&sound);
}

void SoundMixer::haltChannel(int channel)
{
    ReentrantLockGuard guard(mutex);
    if (channels[channel].isPlaying())
    {
        channels[channel].halt();
    }
}

bool SoundMixer::isPlaying(int channel) const
{
    ReentrantLockGuard guard(mutex);
    return channels[channel].isPlaying();
}

void SoundMixer::setPanning(int channel, int left, int right)
{
    ReentrantLockGuard guard(mutex);
    channels[channel].setPanning(left, right);
}

void SoundMixer::setMusic(SoundSource *inMusic)
{
    ReentrantLockGuard guard(mutex);
    music = inMusic;
}

void SoundMixer::addEffect(SoundSource *effect)
{
    ReentrantLockGuard guard(mutex);
    effects.add(effect);
}

void SoundMixer::removeEffect(SoundSource *effect)
{
    ReentrantLockGuard guard(mutex);
    const long int index = effects.indexOf(effect);
    if (index >= 0)
    {
        effects.remove(index);
    }
}

void SoundMixer::lock()
{
    mutex.lock();
}

void SoundMixer::unlock()
{
    mutex.unlock();
}

void SoundMixer::fill(short *samples, int frames)
{
    ReentrantLockGuard guard(mutex);
    const int deviceChannels = device->getChannels();
    if (deviceChannels == STEREO)
    {
        mixStereo(samples, frames);
        return;
    }
    short *stereo = roomFor(mixedSamples, frames);
    mixStereo(stereo, frames);
    spread(stereo, samples, frames, deviceChannels);
}

bool SoundMixer::isLive() const
{
    return true;
}

void SoundMixer::mixStereo(short *samples, int frames)
{
    if (music != nullptr)
    {
        music->fill(samples, frames);
    }
    else
    {
        silence(samples, frames * STEREO);
    }
    for (Channel &channel : channels)
    {
        if (channel.isPlaying())
        {
            channel.addTo(samples, frames);
        }
    }
    for (long int i = 0; i < effects.size(); i++)
    {
        short *effect = roomFor(effectSamples, frames);
        effects.get(i)->fill(effect, frames);
        for (int j = 0; j < frames * STEREO; j++)
        {
            samples[j] = saturate(samples[j] + effect[j]);
        }
    }
}

void SoundMixer::spread(const short *stereo, short *samples, int frames, int deviceChannels)
{
    for (int i = 0; i < frames; i++)
    {
        const short left = stereo[2 * i];
        const short right = stereo[2 * i + 1];
        for (int channel = 0; channel < deviceChannels; channel++)
        {
            short value = 0;
            if (deviceChannels == 1)
            {
                value = static_cast<short>((left + right) / 2);
            }
            else if (channel < STEREO)
            {
                value = channel == 0 ? left : right;
            }
            samples[i * deviceChannels + channel] = value;
        }
    }
}

short SoundMixer::saturate(int value)
{
    return static_cast<short>(java::Math::max(-32768, java::Math::min(32767, value)));
}

short *SoundMixer::roomFor(java::ArrayList<short> &buffer, int frames)
{
    while (buffer.size() < static_cast<long int>(frames) * STEREO)
    {
        buffer.add(0);
    }
    return buffer.size() > 0 ? &buffer.get(0) : nullptr;
}

int SoundMixer::framesOfPeriod(int sampleRate, int milliseconds)
{
    const int most = sampleRate * milliseconds / 1000;
    int frames = 1;
    while (frames * 2 <= most)
    {
        frames *= 2;
    }
    return frames;
}

void SoundMixer::scale(short *samples, int count, int volume)
{
    if (volume == MAX_VOLUME)
    {
        return;
    }
    for (int i = 0; i < count; i++)
    {
        samples[i] = static_cast<short>(samples[i] * volume / MAX_VOLUME);
    }
}

void SoundMixer::silence(short *samples, int count)
{
    for (int i = 0; i < count; i++)
    {
        samples[i] = 0;
    }
}
