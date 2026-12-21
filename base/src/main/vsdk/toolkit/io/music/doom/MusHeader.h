#ifndef __VSDK_MUS_HEADER__
#define __VSDK_MUS_HEADER__

#include "java/util/ArrayList.txx"

/**
The header of a music lump of the Doom engine (MUS): where its score is in
the lump, how many channels it uses, and the instruments that it plays, so
that a program loads only those. An instrument is a program of General MIDI,
from 0 to 127, or 100 plus the key of a percussion one (135 to 181).

C++ port of Java's `vsdk.toolkit.io.music.doom.MusHeader`.
*/
class MusHeader
{
  public:
    /// What is added to the key of a percussion instrument
    static constexpr int PERCUSSION_OFFSET = 100;
    static constexpr int FIRST_PERCUSSION_INSTRUMENT = 128;

  private:
    int scoreLength;
    int scoreStart;
    int primaryChannels;
    int secondaryChannels;
    java::ArrayList<int> instruments;

  public:
    MusHeader(int inScoreLength, int inScoreStart, int inPrimaryChannels, int inSecondaryChannels,
              const java::ArrayList<int> &inInstruments);

    /**
    The bytes of the score
    */
    int getScoreLength() const;

    /**
    The byte of the lump where the score starts
    */
    int getScoreStart() const;

    /**
    The channels used from 0 on, without the percussion one
    */
    int getPrimaryChannels() const;

    /**
    The channels used from 10 on
    */
    int getSecondaryChannels() const;

    int getInstrumentCount() const;

    int getInstrument(int index) const;
};

inline int MusHeader::getScoreLength() const
{
    return scoreLength;
}

inline int MusHeader::getScoreStart() const
{
    return scoreStart;
}

inline int MusHeader::getPrimaryChannels() const
{
    return primaryChannels;
}

inline int MusHeader::getSecondaryChannels() const
{
    return secondaryChannels;
}

#endif
