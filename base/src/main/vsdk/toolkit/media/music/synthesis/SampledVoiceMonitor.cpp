#include "java/lang/Math.h"
#include "vsdk/toolkit/media/music/synthesis/SampledRegion.h"
#include "vsdk/toolkit/media/music/synthesis/SampledVoiceMonitor.h"

namespace
{

constexpr double KEYS_OF_OCTAVE = 12.0;
constexpr double LONGEST_ADVANCE = 0.25;

} // namespace

SampledVoiceMonitor::SampledVoiceMonitor()
    : region(nullptr), state(), endingWithKey(true), active(false), released(false), speed(0.0), position(0.0),
      pressedSeconds(0.0), releasedSeconds(0.0)
{
}

bool SampledVoiceMonitor::endsWithKey(const SampledRegion &region, bool percussion)
{
    return !percussion || region.hasLoop();
}

double SampledVoiceMonitor::speedOf(const SampledRegion &region, int key)
{
    return region.getSampleRate() *
           java::Math::pow(2.0, (region.pitchOf(key) - region.getRootPitch()) / KEYS_OF_OCTAVE);
}

void SampledVoiceMonitor::start(const SampledRegion &inRegion, int key, bool percussion)
{
    region = &inRegion;
    state.start(inRegion.getEnvelope());
    endingWithKey = endsWithKey(inRegion, percussion);
    active = true;
    released = false;
    speed = speedOf(inRegion, key);
    position = 0.0;
    pressedSeconds = 0.0;
    releasedSeconds = 0.0;
}

void SampledVoiceMonitor::release()
{
    released = true;
    if (active && endingWithKey)
    {
        state.release();
    }
}

void SampledVoiceMonitor::stop()
{
    active = false;
}

void SampledVoiceMonitor::advance(double seconds)
{
    const double advanced = java::Math::min(seconds, LONGEST_ADVANCE);
    if (released)
    {
        releasedSeconds += advanced;
    }
    else
    {
        pressedSeconds += advanced;
    }
    if (!active)
    {
        return;
    }
    state.advance(advanced);
    position += speed * advanced;
    active = !state.isEnded() && (region->hasLoop() || position < region->getSamples().size());
}
