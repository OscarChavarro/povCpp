#include "java/lang/Math.h"
#include "vsdk/toolkit/media/sound/PcmSound.h"
#include "vsdk/toolkit/media/sound/PcmSoundConverter.h"
#include "vsdk/toolkit/media/sound/SoundDevice.h"
#include "vsdk/toolkit/media/sound/StreamedPcmSoundOutput.h"

constexpr int StreamedPcmSoundOutput::PERIODS_PER_SECOND;
constexpr int StreamedPcmSoundOutput::PERIODS_AHEAD;
constexpr int StreamedPcmSoundOutput::PERIODS_OF_SILENCE;

StreamedPcmSoundOutput::StreamedPcmSoundOutput(const PcmSound &inSound, SoundDevice &inDevice)
    : sound(inSound), device(inDevice), started(false), firstFrame(0.0), framesGiven(0)
{
}

StreamedPcmSoundOutput::~StreamedPcmSoundOutput()
{
    if (started)
    {
        device.close();
    }
}

bool StreamedPcmSoundOutput::start(double seconds)
{
    stop();
    const int rate = sound.getSampleRate();
    if (rate <= 0)
    {
        return false;
    }
    firstFrame = seconds * rate;
    framesGiven.set(0);
    started = device.open(rate, sound.getChannels(), java::Math::max(1, rate / PERIODS_PER_SECOND), this);
    return started;
}

void StreamedPcmSoundOutput::stop()
{
    if (started)
    {
        started = false;
        device.close();
    }
}

bool StreamedPcmSoundOutput::isPlaying() const
{
    if (!started || !device.isOpen())
    {
        return false;
    }
    const double silence =
        static_cast<double>(PERIODS_OF_SILENCE * device.getFramesPerPeriod()) / device.getSampleRate();
    return getPosition() < sound.getDuration() + silence;
}

double StreamedPcmSoundOutput::getPosition() const
{
    if (!started)
    {
        return 0.0;
    }
    const long long ahead = static_cast<long long>(PERIODS_AHEAD) * device.getFramesPerPeriod();
    const long long given = framesGiven.get();
    const long long heard = given > ahead ? given - ahead : 0;
    return firstFrame / sound.getSampleRate() + static_cast<double>(heard) / device.getSampleRate();
}

void StreamedPcmSoundOutput::dispose()
{
    stop();
}

void StreamedPcmSoundOutput::fill(short *samples, int frames)
{
    const int channels = device.getChannels();
    const double step = static_cast<double>(sound.getSampleRate()) / device.getSampleRate();
    const long long given = framesGiven.get();
    int at = 0;
    for (int i = 0; i < frames; i++)
    {
        const double frame = firstFrame + static_cast<double>(given + i) * step;
        for (int channel = 0; channel < channels; channel++)
        {
            samples[at] = PcmSoundConverter::sampleAt(sound, frame, channel, channels);
            at++;
        }
    }
    framesGiven.addAndGet(frames);
}
