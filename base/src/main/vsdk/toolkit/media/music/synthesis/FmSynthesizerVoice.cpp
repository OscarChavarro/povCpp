#include "java/lang/Math.h"
#include "vsdk/toolkit/media/music/GeneralMidi.h"
#include "vsdk/toolkit/media/music/synthesis/FmSynthesizer.h"
#include "vsdk/toolkit/media/music/synthesis/FmSynthesizerVoice.h"
#include "vsdk/toolkit/media/music/synthesis/FmVoice.h"

constexpr double FmSynthesizerVoice::MODULATION_DEPTH;

FmSynthesizerVoice::FmSynthesizerVoice()
    : modulator(), carrier(), active(false), sampleRate(1.0), pan(GeneralMidi::CENTERED_PAN), audible(true), pitch(0.0),
      feedback(0.0), added(false), modulatorLevel(0.0), carrierLevel(0.0), last(0.0), lastButOne(0.0)
{
}

double FmSynthesizerVoice::feedbackOf(const FmVoice &data)
{
    return data.getFeedback() == 0 ? 0.0 : java::Math::pow(2.0, data.getFeedback() - FmVoice::LAST_FEEDBACK);
}

void FmSynthesizerVoice::setSampleRate(double inSampleRate)
{
    sampleRate = inSampleRate;
}

void FmSynthesizerVoice::start(const FmVoice &data, double inPitch, double bend)
{
    active = true;
    pitch = inPitch;
    added = data.isAdditive();
    feedback = feedbackOf(data);
    last = 0.0;
    lastButOne = 0.0;
    const double frequency = FmSynthesizer::frequencyOf(pitch + bend);
    modulator.start(data.getModulator(), sampleRate, frequency);
    carrier.start(data.getCarrier(), sampleRate, frequency);
    modulatorLevel = modulator.getLevel();
    carrierLevel = carrier.getLevel();
}

void FmSynthesizerVoice::setLoss(double decibels)
{
    carrier.setLevel(carrierLevel + decibels);
    if (added)
    {
        modulator.setLevel(java::Math::max(modulatorLevel, decibels));
    }
}

void FmSynthesizerVoice::setBend(double bend)
{
    const double frequency = FmSynthesizer::frequencyOf(pitch + bend);
    modulator.setFrequency(frequency);
    carrier.setFrequency(frequency);
}

void FmSynthesizerVoice::releaseSound()
{
    modulator.release();
    carrier.release();
}

void FmSynthesizerVoice::silence()
{
    active = false;
}

void FmSynthesizerVoice::setPlace(int inPan, bool inAudible)
{
    pan = inPan;
    audible = inAudible;
}

void FmSynthesizerVoice::addTo(double *leftSide, double *rightSide, int samples, double left, double right,
                               double tremolo, double vibrato)
{
    modulator.startBlock(samples, tremolo);
    carrier.startBlock(samples, tremolo);
    for (int i = 0; i < samples; i++)
    {
        const double moved = modulator.nextSample((last + lastButOne) * feedback, vibrato);
        lastButOne = last;
        last = moved;
        const double sample =
            added ? moved + carrier.nextSample(0.0, vibrato) : carrier.nextSample(moved * MODULATION_DEPTH, vibrato);
        leftSide[i] += sample * left;
        rightSide[i] += sample * right;
    }
    if (carrier.isOff() && (!added || modulator.isOff()))
    {
        active = false;
    }
}
