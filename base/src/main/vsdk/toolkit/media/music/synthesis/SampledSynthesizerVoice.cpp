#include "java/lang/Math.h"
#include "vsdk/toolkit/media/music/GeneralMidi.h"
#include "vsdk/toolkit/media/music/synthesis/SampledEnvelope.h"
#include "vsdk/toolkit/media/music/synthesis/SampledOscillation.h"
#include "vsdk/toolkit/media/music/synthesis/SampledRegion.h"
#include "vsdk/toolkit/media/music/synthesis/SampledSynthesizerVoice.h"
#include "vsdk/toolkit/media/music/synthesis/SampledVoiceMonitor.h"

namespace
{

constexpr double KEYS_OF_OCTAVE = 12.0;
/// The steps of a sample of 16 bits at each side of the silence
constexpr double FULL_SCALE = 32768.0;

double amplitudeOf(double decibels)
{
    return decibels >= SampledEnvelope::SILENCE ? 0.0 : java::Math::pow(10.0, -decibels / 20.0);
}

} // namespace

SampledSynthesizerVoice::SampledSynthesizerVoice()
    : region(nullptr), envelope(), sampleRate(1.0), active(false), endsWithKey(true), pan(GeneralMidi::CENTERED_PAN),
      audible(true), transposition(0.0), bend(0.0), position(0.0), time(0.0), loss(0.0), gain(0.0)
{
}

void SampledSynthesizerVoice::setSampleRate(double value)
{
    sampleRate = value;
}

void SampledSynthesizerVoice::start(const SampledRegion &inRegion, double pitch, double inBend, bool percussion)
{
    region = &inRegion;
    envelope.start(inRegion.getEnvelope());
    active = true;
    endsWithKey = SampledVoiceMonitor::endsWithKey(inRegion, percussion);
    transposition = pitch - inRegion.getRootPitch();
    bend = inBend;
    position = 0.0;
    time = 0.0;
    loss = 0.0;
    gain = 0.0;
}

void SampledSynthesizerVoice::releaseSound()
{
    if (endsWithKey)
    {
        envelope.release();
    }
}

void SampledSynthesizerVoice::silence()
{
    active = false;
}

void SampledSynthesizerVoice::setBend(double value)
{
    bend = value;
}

void SampledSynthesizerVoice::setLoss(double decibels)
{
    loss = decibels;
}

void SampledSynthesizerVoice::setPlace(int inPan, bool inAudible)
{
    const double balance = region == nullptr ? 0.0 : region->getBalance();
    const double place = inPan + balance * GeneralMidi::CENTERED_PAN;
    pan = java::Math::max(0.0, java::Math::min(static_cast<double>(GeneralMidi::LAST_VALUE), place));
    audible = inAudible;
}

double SampledSynthesizerVoice::neighbourAt(int frame) const
{
    const java::ArrayList<short> &samples = region->getSamples();
    const int place = java::Math::max(0, frame);
    return place < samples.size() ? samples.get(place) : region->getPlayedSample(place);
}

double SampledSynthesizerVoice::sampleAt(double place) const
{
    const int frame = static_cast<int>(place);
    const double part = place - frame;
    const double before = neighbourAt(frame - 1);
    const double here = neighbourAt(frame);
    const double next = neighbourAt(frame + 1);
    const double later = neighbourAt(frame + 2);
    const double slope = 0.5 * (next - before);
    const double nextSlope = 0.5 * (later - here);
    const double difference = here - next;
    return (((2.0 * difference + slope + nextSlope) * part - 3.0 * difference - 2.0 * slope - nextSlope) * part +
            slope) *
               part +
           here;
}

void SampledSynthesizerVoice::addTo(double *leftSide, double *rightSide, int samples, double left, double right)
{
    const double seconds = samples / sampleRate;
    envelope.advance(seconds);
    active = active && !envelope.isEnded();
    const SampledOscillation &tremolo = region->getTremolo();
    const SampledOscillation &vibrato = region->getVibrato();
    double nextGain = active ? amplitudeOf(envelope.getLoss() + loss) / FULL_SCALE : 0.0;
    if (!tremolo.isStill())
    {
        nextGain *= 1.0 - 0.5 * tremolo.getDepth() * (1.0 + tremolo.valueAt(time));
    }
    const double moved = vibrato.isStill() ? 0.0 : vibrato.getDepth() * vibrato.valueAt(time);
    const double step = region->getSampleRate() / sampleRate *
                        java::Math::pow(2.0, (transposition + bend + moved) / KEYS_OF_OCTAVE);
    const double gainStep = (nextGain - gain) / samples;
    const double loopStart = region->getLoopStart();
    const double loopLength = region->getLoopLength();
    const double turn = region->isLoopedBothWays() ? loopStart + 0.5 * loopLength : loopStart + loopLength;
    const double end = loopLength > 0.0 ? loopStart + loopLength : static_cast<double>(region->getSamples().size());

    for (int i = 0; i < samples; i++)
    {
        while (position >= end)
        {
            if (loopLength <= 0.0)
            {
                active = false;
                return;
            }
            position -= loopLength;
        }
        const double place = position >= turn && loopLength > 0.0 ? 2.0 * turn - position : position;
        gain += gainStep;
        const double sample = sampleAt(place) * gain;
        leftSide[i] += sample * left;
        rightSide[i] += sample * right;
        position += step;
    }
    gain = nextGain;
    time += seconds;
}
