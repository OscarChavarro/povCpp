#ifndef __VSDK_SAMPLED_ENVELOPE__
#define __VSDK_SAMPLED_ENVELOPE__

/**
How loud a `SampledRegion` is along a note: the decibels that it loses, which go from silence to six levels, one after
the other, each one at its own speed. While the key of the note is pressed, a held envelope stays at its third level;
when the key is released, every envelope goes on to the fourth one. After the last level, the note ends if its key is
released or if the level is silence.

C++ port of Java's `vsdk.toolkit.media.music.synthesis.SampledEnvelope`.
*/
class SampledEnvelope
{
  public:
    static constexpr int LEVELS = 6;
    /// The level where a held envelope waits for the release of the key
    static constexpr int HELD_LEVEL = 2;
    /// The level where the release of the key goes
    static constexpr int RELEASED_LEVEL = 3;
    /// The decibels of the silence
    static constexpr double SILENCE = 96.0;
    /// The decibels where a note that goes on by itself is not heard any more
    static constexpr double UNHEARD = 72.0;

  private:
    double levels[LEVELS];
    double speeds[LEVELS];
    bool held;

  public:
    /**
    @param inLevels the decibels that are lost in each level, from 0 to SILENCE
    @param inSpeeds the decibels of a second in the way to each level
    */
    SampledEnvelope(const double *inLevels, const double *inSpeeds, bool inHeld);

    /**
    The envelope of a sound without one: as loud as its samples until the key is released
    */
    static SampledEnvelope flat();

    /**
    The same levels and speeds, held or not
    */
    SampledEnvelope withHold(bool inHeld) const;

    double getLevel(int index) const;

    double getSpeed(int index) const;

    bool isHeld() const;
};

inline double SampledEnvelope::getLevel(int index) const
{
    return levels[index];
}

inline double SampledEnvelope::getSpeed(int index) const
{
    return speeds[index];
}

inline bool SampledEnvelope::isHeld() const
{
    return held;
}

#endif
