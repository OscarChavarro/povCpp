#include "java/lang/Math.h"
#include "vsdk/toolkit/media/music/GeneralMidi.h"
#include "vsdk/toolkit/media/music/synthesis/SampledSynthesizer.h"

namespace
{

/// The gain of a voice, which makes the music as loud as the one of `FmSynthesizer`
constexpr double VOICE_GAIN = 0.48;

} // namespace

constexpr int SampledSynthesizer::VOICES;
constexpr int SampledSynthesizer::BLOCK;

SampledSynthesizer::SampledSynthesizer(const SampledInstrumentBank &bank) : notes(bank, voices, VOICES)
{
    reset(44100);
}

void SampledSynthesizer::reset(int sampleRate)
{
    for (int i = 0; i < VOICES; i++)
    {
        voices[i].setSampleRate(sampleRate);
    }
    notes.reset();
}

void SampledSynthesizer::setChannelAudible(int channel, bool audible)
{
    notes.setChannelAudible(channel, audible);
}

void SampledSynthesizer::processEvent(const MidiEvent &event)
{
    notes.processEvent(event);
}

void SampledSynthesizer::render(short *samples, int firstFrame, int frames)
{
    for (int done = 0; done < frames; done += BLOCK)
    {
        renderBlock(samples, firstFrame + done, java::Math::min(static_cast<int>(BLOCK), frames - done));
    }
}

void SampledSynthesizer::renderBlock(short *samples, int firstFrame, int frames)
{
    for (int i = 0; i < frames; i++)
    {
        leftSide[i] = 0.0;
        rightSide[i] = 0.0;
    }
    for (int i = 0; i < VOICES; i++)
    {
        SampledSynthesizerVoice &voice = voices[i];
        if (voice.isActive())
        {
            // The same power at any place between both sides
            const double angle = 0.5 * java::Math::PI * voice.getPan() / GeneralMidi::LAST_VALUE;
            const double gain = voice.isAudible() ? VOICE_GAIN : 0.0;
            voice.addTo(leftSide, rightSide, frames, gain * java::Math::cos(angle), gain * java::Math::sin(angle));
        }
    }
    for (int i = 0; i < frames; i++)
    {
        samples[2 * (firstFrame + i)] = toSample(leftSide[i]);
        samples[2 * (firstFrame + i) + 1] = toSample(rightSide[i]);
    }
}

short SampledSynthesizer::toSample(double value)
{
    return static_cast<short>(java::Math::round(32767.0 * java::Math::max(-1.0, java::Math::min(1.0, value))));
}
