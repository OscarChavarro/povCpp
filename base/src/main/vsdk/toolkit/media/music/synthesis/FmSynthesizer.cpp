#include "java/lang/Math.h"
#include "vsdk/toolkit/media/music/GeneralMidi.h"
#include "vsdk/toolkit/media/music/synthesis/FmInstrument.h"
#include "vsdk/toolkit/media/music/synthesis/FmSynthesizer.h"
#include "vsdk/toolkit/media/music/synthesis/FmVoice.h"

namespace
{

/// The gain of a voice: several of them are heard at once
constexpr double VOICE_GAIN = 0.2;
constexpr double TREMOLO_FREQUENCY = 3.7;
constexpr double VIBRATO_FREQUENCY = 6.1;
/// The frequency of the key 0
constexpr double FIRST_FREQUENCY = 8.1758;
constexpr int KEYS_OF_OCTAVE = 12;
/// The keys that the chips play: the other ones go up or down by octaves to them
constexpr int FIRST_KEY = 12;
constexpr int LAST_KEY = 107;

} // namespace

constexpr int FmSynthesizer::VOICES;
constexpr int FmSynthesizer::BLOCK;

FmSynthesizer::FmSynthesizer(const FmInstrumentBank &inBank)
    : notes(inBank, playedVoices, VOICES), sampleRate(44100.0), time(0.0)
{
    for (int i = 0; i < VOICES; i++)
    {
        playedVoices[i] = &voices[i];
    }
    reset(44100);
}

double FmSynthesizer::frequencyOf(double pitch)
{
    return FIRST_FREQUENCY * java::Math::pow(2.0, pitch / KEYS_OF_OCTAVE);
}

double FmSynthesizer::pitchOf(const FmInstrument &instrument, int voice, int key)
{
    int sounded = key;
    if (instrument.hasFixedKey())
    {
        sounded = instrument.getFixedKey();
    }
    sounded += instrument.getVoice(voice).getKeyOffset();
    while (sounded < FIRST_KEY)
    {
        sounded += KEYS_OF_OCTAVE;
    }
    while (sounded > LAST_KEY)
    {
        sounded -= KEYS_OF_OCTAVE;
    }
    return sounded + (voice == 0 ? 0.0 : instrument.getDetune());
}

void FmSynthesizer::reset(int inSampleRate)
{
    sampleRate = inSampleRate;
    time = 0.0;
    for (int i = 0; i < VOICES; i++)
    {
        voices[i].setSampleRate(inSampleRate);
    }
    notes.reset();
}

void FmSynthesizer::setChannelAudible(int channel, bool inAudible)
{
    notes.setChannelAudible(channel, inAudible);
}

void FmSynthesizer::processEvent(const MidiEvent &event)
{
    notes.processEvent(event);
}

void FmSynthesizer::render(short *samples, int firstFrame, int frames)
{
    for (int done = 0; done < frames; done += BLOCK)
    {
        renderBlock(samples, firstFrame + done, java::Math::min(BLOCK, frames - done));
    }
}

void FmSynthesizer::renderBlock(short *samples, int firstFrame, int frames)
{
    for (int i = 0; i < frames; i++)
    {
        leftSide[i] = 0.0;
        rightSide[i] = 0.0;
    }
    const double tremolo = 0.5 - 0.5 * java::Math::cos(2.0 * java::Math::PI * TREMOLO_FREQUENCY * time);
    const double vibrato = java::Math::sin(2.0 * java::Math::PI * VIBRATO_FREQUENCY * time);
    for (int i = 0; i < VOICES; i++)
    {
        FmSynthesizerVoice &voice = voices[i];
        if (voice.isActive())
        {
            // The same power at any place between both sides
            const double angle = 0.5 * java::Math::PI * voice.getPan() / GeneralMidi::LAST_VALUE;
            const double gain = voice.isAudible() ? VOICE_GAIN : 0.0;
            voice.addTo(leftSide, rightSide, frames, gain * java::Math::cos(angle), gain * java::Math::sin(angle),
                        tremolo, vibrato);
        }
    }
    for (int i = 0; i < frames; i++)
    {
        samples[2 * (firstFrame + i)] = toSample(leftSide[i]);
        samples[2 * (firstFrame + i) + 1] = toSample(rightSide[i]);
    }
    time += frames / sampleRate;
}

short FmSynthesizer::toSample(double value)
{
    return static_cast<short>(java::Math::round(32767.0 * java::Math::max(-1.0, java::Math::min(1.0, value))));
}
