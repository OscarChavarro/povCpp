#ifndef __VSDK_FM_INSTRUMENT__
#define __VSDK_FM_INSTRUMENT__

#include "java/lang/String.h"
#include "vsdk/toolkit/media/music/synthesis/FmVoice.h"

/**
An instrument of an `FmInstrumentBank`: one or two voices that play each note,
and its name. It is what the cards with a chip of FM synthesis (the OPL family:
Adlib, Sound Blaster...) played in the games of their time; each game keeps its
instruments in a format of its own, which its reader turns into this.

C++ port of Java's `vsdk.toolkit.media.music.synthesis.FmInstrument`.
*/
class FmInstrument
{
  public:
    /// The fixed key of the instruments that play the key of the note
    static constexpr int NO_FIXED_KEY = -1;

  private:
    java::String name;
    int fixedKey;
    FmVoice firstVoice;
    FmVoice secondVoice;
    bool doubleVoice;
    double detune;

  public:
    // Only used by ArrayList
    FmInstrument();

    /**
    @param inFixedKey the key that it plays whatever the one of the note is, as the percussion, or NO_FIXED_KEY
    @param inDoubleVoice whether the second voice plays too
    @param inDetune the semitones from the first voice to the second one, a part of one to make the sound thicker
    */
    FmInstrument(const java::String &inName, int inFixedKey, const FmVoice &inFirstVoice, const FmVoice &inSecondVoice,
                 bool inDoubleVoice, double inDetune);

    const java::String &getName() const;

    bool hasFixedKey() const;

    int getFixedKey() const;

    const FmVoice &getFirstVoice() const;

    const FmVoice &getSecondVoice() const;

    /**
    @param index 0 for the first voice and 1 for the second one
    */
    const FmVoice &getVoice(int index) const;

    bool isDoubleVoice() const;

    double getDetune() const;
};

inline const java::String &FmInstrument::getName() const
{
    return name;
}

inline int FmInstrument::getFixedKey() const
{
    return fixedKey;
}

inline const FmVoice &FmInstrument::getFirstVoice() const
{
    return firstVoice;
}

inline const FmVoice &FmInstrument::getSecondVoice() const
{
    return secondVoice;
}

inline const FmVoice &FmInstrument::getVoice(int index) const
{
    return index == 0 ? firstVoice : secondVoice;
}

inline bool FmInstrument::isDoubleVoice() const
{
    return doubleVoice;
}

inline double FmInstrument::getDetune() const
{
    return detune;
}

#endif
