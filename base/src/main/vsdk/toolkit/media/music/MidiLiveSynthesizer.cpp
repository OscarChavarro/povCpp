#include "vsdk/toolkit/common/concurrent/ReentrantLockGuard.h"
#include "vsdk/toolkit/media/music/MidiEvent.h"
#include "vsdk/toolkit/media/music/MidiLiveSynthesizer.h"
#include "vsdk/toolkit/media/music/MidiSynthesizer.h"
#include "vsdk/toolkit/media/sound/SoundDevice.h"

constexpr int MidiLiveSynthesizer::SAMPLE_RATE;
constexpr int MidiLiveSynthesizer::STEREO;
constexpr int MidiLiveSynthesizer::PERIODS_PER_SECOND;
constexpr int MidiLiveSynthesizer::WAVE_FRAMES;

MidiLiveSynthesizer::MidiLiveSynthesizer(MidiSynthesizer &inSynthesizer, SoundDevice &inDevice)
    : synthesizer(inSynthesizer), device(inDevice), nextFrame(0), sampleRate(SAMPLE_RATE), playing(false)
{
    for (int i = 0; i < WAVE_FRAMES; i++)
    {
        wave[i] = 0.0;
    }
}

void MidiLiveSynthesizer::processEvent(const MidiEvent &event)
{
    if (!playing || !device.isOpen())
    {
        open();
    }
    give(event);
}

void MidiLiveSynthesizer::give(const MidiEvent &event)
{
    const ReentrantLockGuard guard(mutex);
    synthesizer.processEvent(event);
}

void MidiLiveSynthesizer::open()
{
    synthesizer.reset(SAMPLE_RATE);
    sampleRate = SAMPLE_RATE;
    playing = device.open(SAMPLE_RATE, STEREO, SAMPLE_RATE / PERIODS_PER_SECOND, this);
    // The rate of the device is known only after it is open
    if (playing && device.getSampleRate() != SAMPLE_RATE)
    {
        changeRate(device.getSampleRate());
    }
}

void MidiLiveSynthesizer::changeRate(int rate)
{
    const ReentrantLockGuard guard(mutex);
    sampleRate = rate;
    synthesizer.reset(rate);
}

void MidiLiveSynthesizer::stop()
{
    if (playing)
    {
        playing = false;
        device.close();
        synthesizer.reset(SAMPLE_RATE);
        for (int i = 0; i < WAVE_FRAMES; i++)
        {
            wave[i] = 0.0;
        }
    }
}

void MidiLiveSynthesizer::fill(short *samples, int frames)
{
    const ReentrantLockGuard guard(mutex);
    synthesizer.render(samples, 0, frames);
    for (int i = 0; i < frames; i++)
    {
        wave[nextFrame] = (samples[2 * i] + samples[2 * i + 1]) / 65536.0;
        nextFrame = (nextFrame + 1) % WAVE_FRAMES;
    }
}

void MidiLiveSynthesizer::readWave(double *samples, int count)
{
    const ReentrantLockGuard guard(mutex);
    for (int i = 0; i < count; i++)
    {
        const int age = count - i;
        samples[i] = age > WAVE_FRAMES ? 0.0 : wave[(nextFrame + WAVE_FRAMES - age) % WAVE_FRAMES];
    }
}
