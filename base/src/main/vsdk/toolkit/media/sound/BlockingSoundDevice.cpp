#include "java/lang/System.h"
#include "java/lang/Thread.h"
#include "vsdk/toolkit/media/sound/BlockingSoundDevice.h"
#include "vsdk/toolkit/media/sound/SoundSource.h"

constexpr int BlockingSoundDevice::BUFFERED_PERIODS;
constexpr long long BlockingSoundDevice::NANOSECONDS;
constexpr long long BlockingSoundDevice::NANOSECONDS_OF_MILLISECOND;
constexpr long long BlockingSoundDevice::MOST_NANOSECONDS_AHEAD;

BlockingSoundDevice::BlockingSoundDevice()
    : sampleRate(0), channels(0), framesPerPeriod(0), period(), source(nullptr), running(0), thread(nullptr)
{
}

BlockingSoundDevice::~BlockingSoundDevice()
{
}

void BlockingSoundDevice::setFormat(int inSampleRate, int inChannels, int inFramesPerPeriod)
{
    sampleRate = inSampleRate;
    channels = inChannels;
    framesPerPeriod = inFramesPerPeriod;
}

bool BlockingSoundDevice::waitsWhenFull() const
{
    return true;
}

bool BlockingSoundDevice::open(int inSampleRate, int inChannels, int inFramesPerPeriod, SoundSource *inSource)
{
    close();
    if (!openLine(inSampleRate, inChannels, inFramesPerPeriod))
    {
        return false;
    }
    period.clear();
    for (int i = 0; i < framesPerPeriod * channels; i++)
    {
        period.add(0);
    }
    source = inSource;
    running.set(1);
    thread = new java::Thread(this);
    thread->setName("SoundDevice");
    thread->start();
    return true;
}

void BlockingSoundDevice::close()
{
    if (thread == nullptr)
    {
        return;
    }
    running.set(0);
    thread->join();
    delete thread;
    thread = nullptr;
    closeLine();
    source = nullptr;
}

bool BlockingSoundDevice::isOpen() const
{
    return running.get() != 0;
}

int BlockingSoundDevice::getSampleRate() const
{
    return sampleRate;
}

int BlockingSoundDevice::getChannels() const
{
    return channels;
}

int BlockingSoundDevice::getFramesPerPeriod() const
{
    return framesPerPeriod;
}

void BlockingSoundDevice::run()
{
    const long long start = java::System::nanoTime();
    const long long buffered = static_cast<long long>(BUFFERED_PERIODS) * framesPerPeriod;
    const long long allowed = waitsWhenFull() && !source->isLive() ? MOST_NANOSECONDS_AHEAD : 0;
    long long framesWritten = 0;
    while (isOpen())
    {
        const long long ahead =
            (framesWritten - buffered) * NANOSECONDS / sampleRate - (java::System::nanoTime() - start) - allowed;
        if (ahead > 0)
        {
            java::Thread::sleep(ahead / NANOSECONDS_OF_MILLISECOND + 1);
        }
        source->fill(&period.get(0), framesPerPeriod);
        framesWritten += framesPerPeriod;
        if (!writeToLine(&period.get(0), framesPerPeriod))
        {
            running.set(0);
        }
    }
}
