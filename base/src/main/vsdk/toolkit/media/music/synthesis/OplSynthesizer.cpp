#include "java/lang/Math.h"
#include "vsdk/toolkit/media/music/MidiEvent.h"
#include "vsdk/toolkit/media/music/synthesis/FmInstrumentBank.h"
#include "vsdk/toolkit/media/music/synthesis/FmNotes.h"
#include "vsdk/toolkit/media/music/synthesis/OplChip.h"
#include "vsdk/toolkit/media/music/synthesis/OplSynthesizer.h"
#include "vsdk/toolkit/media/music/synthesis/OplSynthesizerVoice.h"

namespace
{

/// The gain of the sum of the channels, which makes the music as loud as the one of `FmSynthesizer`
constexpr double GAIN = 1.35;

} // namespace

constexpr int OplSynthesizer::POINTS;

OplSynthesizer::OplSynthesizer(const FmInstrumentBank &bank, bool inOpl3)
    : chip(), opl3(inOpl3),
      notes(bank, voices, inOpl3 ? OplChip::CHANNELS : OplChip::CHANNELS_OF_HALF), step(1.0), part(0.0)
{
    for (int i = 0; i < OplChip::CHANNELS; i++)
    {
        voices[i] = new OplSynthesizerVoice(chip, i);
    }
    reset(OplChip::SAMPLE_RATE);
}

OplSynthesizer::~OplSynthesizer()
{
    for (int i = 0; i < OplChip::CHANNELS; i++)
    {
        delete voices[i];
    }
}

void OplSynthesizer::reset(int sampleRate)
{
    notes.reset();
    chip.reset();
    chip.write(OplChip::NEW_MODE, opl3 ? 1 : 0);
    chip.write(OplChip::TEST, OplChip::CHOOSES_WAVEFORMS);
    chip.write(OplChip::KEYBOARD_SPLIT, OplChip::SPLITS_BY_SECOND_BIT);
    for (int i = 0; i < POINTS; i++)
    {
        leftSide[i] = 0.0;
        rightSide[i] = 0.0;
    }
    step = static_cast<double>(OplChip::SAMPLE_RATE) / sampleRate;
    part = 0.0;
}

void OplSynthesizer::processEvent(const MidiEvent &event)
{
    notes.processEvent(event);
}

void OplSynthesizer::setChannelAudible(int channel, bool audible)
{
    notes.setChannelAudible(channel, audible);
}

void OplSynthesizer::render(short *samples, int firstFrame, int frames)
{
    for (int i = firstFrame; i < firstFrame + frames; i++)
    {
        part += step;
        while (part >= 1.0)
        {
            advanceChip();
            part -= 1.0;
        }
        samples[2 * i] = toSample(interpolate(leftSide, part));
        samples[2 * i + 1] = toSample(interpolate(rightSide, part));
    }
}

void OplSynthesizer::advanceChip()
{
    for (int i = 1; i < POINTS; i++)
    {
        leftSide[i - 1] = leftSide[i];
        rightSide[i - 1] = rightSide[i];
    }
    chip.advance();
    leftSide[POINTS - 1] = chip.getLeft();
    rightSide[POINTS - 1] = chip.getRight();
}

double OplSynthesizer::interpolate(const double *points, double t)
{
    const double slope = 0.5 * (points[2] - points[0]);
    const double nextSlope = 0.5 * (points[3] - points[1]);
    const double difference = points[1] - points[2];
    return (((2.0 * difference + slope + nextSlope) * t - 3.0 * difference - 2.0 * slope - nextSlope) * t + slope) * t +
           points[1];
}

short OplSynthesizer::toSample(double value)
{
    return static_cast<short>(java::Math::round(java::Math::max(-32768.0, java::Math::min(32767.0, GAIN * value))));
}
