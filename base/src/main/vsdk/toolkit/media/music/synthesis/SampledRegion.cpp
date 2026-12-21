#include "java/lang/Math.h"
#include "vsdk/toolkit/media/music/GeneralMidi.h"
#include "vsdk/toolkit/media/music/synthesis/SampledRegion.h"

SampledRegion::SampledRegion() : SampledRegion(java::ArrayList<short>(), 1, 0.0)
{
}

SampledRegion::SampledRegion(const java::ArrayList<short> &inSamples, int inSampleRate, double inRootPitch)
    : samples(inSamples), sampleRate(inSampleRate), rootPitch(inRootPitch), lowPitch(0.0),
      highPitch(GeneralMidi::KEYS), loopStart(0.0), loopEnd(0.0), loopedBothWays(false), scaleKey(0), scale(1.0),
      balance(0.0), envelope(SampledEnvelope::flat()), tremolo(SampledOscillation::still()),
      vibrato(SampledOscillation::still())
{
}

void SampledRegion::setPitches(double low, double high)
{
    lowPitch = low;
    highPitch = high;
}

void SampledRegion::setLoop(double start, double end, bool bothWays)
{
    loopStart = start;
    loopEnd = java::Math::min(end, static_cast<double>(samples.size()));
    loopedBothWays = bothWays;
}

double SampledRegion::getLoopLength() const
{
    if (!hasLoop())
    {
        return 0.0;
    }
    return loopedBothWays ? 2.0 * (loopEnd - loopStart) : loopEnd - loopStart;
}

int SampledRegion::getPlayedFrame(int frame) const
{
    if (!hasLoop())
    {
        return frame;
    }
    int place = frame;
    const int start = static_cast<int>(java::Math::round(loopStart));
    const int length = java::Math::max(1, static_cast<int>(java::Math::round(getLoopLength())));
    if (place >= start + length)
    {
        place = start + (place - start) % length;
    }
    if (loopedBothWays && place >= start + length / 2)
    {
        place = 2 * start + length - 1 - place;
    }
    return place;
}

int SampledRegion::getPlayedSample(int frame) const
{
    const int place = getPlayedFrame(frame);
    return place < 0 || place >= samples.size() ? 0 : samples.get(place);
}

void SampledRegion::setScale(int key, double semitones)
{
    scaleKey = key;
    scale = semitones;
}

double SampledRegion::pitchOf(int key) const
{
    return scaleKey + (key - scaleKey) * scale;
}

void SampledRegion::setBalance(double value)
{
    balance = value;
}

void SampledRegion::setEnvelope(const SampledEnvelope &value)
{
    envelope = value;
}

void SampledRegion::setTremolo(const SampledOscillation &value)
{
    tremolo = value;
}

void SampledRegion::setVibrato(const SampledOscillation &value)
{
    vibrato = value;
}
