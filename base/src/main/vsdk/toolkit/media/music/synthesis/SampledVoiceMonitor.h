#ifndef __VSDK_SAMPLED_VOICE_MONITOR__
#define __VSDK_SAMPLED_VOICE_MONITOR__

#include "vsdk/toolkit/media/music/synthesis/SampledEnvelopeState.h"

class SampledRegion;

/**
Follows the envelope of a note of a `SampledRegion`, and the place of its samples that is heard, without its sound, so
that a view shows them while a synthesizer plays the note in another thread

C++ port of Java's `vsdk.toolkit.media.music.synthesis.SampledVoiceMonitor`.
C++ port note: the region is not owned, and must live while the note is followed.
*/
class SampledVoiceMonitor
{
  private:
    const SampledRegion *region;
    SampledEnvelopeState state;
    /// Whether the release of the key is heard in the note
    bool endingWithKey;
    bool active;
    bool released;
    /// The frames of the region that are heard in a second, and the ones that were heard, as if the loops were not
    /// there
    double speed;
    double position;
    /// The seconds since the key was pressed, and since it was released
    double pressedSeconds;
    double releasedSeconds;

  public:
    SampledVoiceMonitor();

    /**
    Whether the release of a key is heard in a region: a percussion without a loop sounds until its end
    */
    static bool endsWithKey(const SampledRegion &region, bool percussion);

    /**
    The frames of a region that a key plays in a second
    */
    static double speedOf(const SampledRegion &region, int key);

    void start(const SampledRegion &inRegion, int key, bool percussion);

    void release();

    void stop();

    /**
    Goes on with the note. A pause of who calls it is not seen as a jump of the note
    */
    void advance(double seconds);

    /**
    Whether the note is heard still
    */
    bool isActive() const;

    bool isReleased() const;

    double getPressedSeconds() const;

    double getReleasedSeconds() const;

    /**
    The decibels that the envelope takes from the note, up to SampledEnvelope::SILENCE
    */
    double getLoss() const;

    /**
    The frames heard since the start, as the ones of `SampledRegion::getPlayedSample`
    */
    double getPosition() const;
};

inline bool SampledVoiceMonitor::isActive() const
{
    return active;
}

inline bool SampledVoiceMonitor::isReleased() const
{
    return released;
}

inline double SampledVoiceMonitor::getPressedSeconds() const
{
    return pressedSeconds;
}

inline double SampledVoiceMonitor::getReleasedSeconds() const
{
    return releasedSeconds;
}

inline double SampledVoiceMonitor::getLoss() const
{
    return state.getLoss();
}

inline double SampledVoiceMonitor::getPosition() const
{
    return position;
}

#endif
