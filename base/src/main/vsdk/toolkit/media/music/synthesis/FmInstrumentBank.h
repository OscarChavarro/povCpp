#ifndef __VSDK_FM_INSTRUMENT_BANK__
#define __VSDK_FM_INSTRUMENT_BANK__

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/media/music/synthesis/FmInstrument.h"

/**
The instruments of an `FmSynthesizer`: one for each program, and one for each
key of the percussion from a first one on

C++ port of Java's `vsdk.toolkit.media.music.synthesis.FmInstrumentBank`.
*/
class FmInstrumentBank
{
  private:
    java::ArrayList<FmInstrument> programs;
    java::ArrayList<FmInstrument> percussions;
    int firstPercussionKey;

  public:
    FmInstrumentBank(const java::ArrayList<FmInstrument> &inPrograms,
                     const java::ArrayList<FmInstrument> &inPercussions, int inFirstPercussionKey);

    int getProgramCount() const;

    const FmInstrument &getProgram(int program) const;

    /**
    The instruments of the programs and of the percussion
    */
    int getInstrumentCount() const;

    /**
    The programs come first, and then the percussion
    */
    const FmInstrument &getInstrument(int index) const;

    int getPercussionCount() const;

    bool hasPercussion(int key) const;

    int getFirstPercussionKey() const;

    const FmInstrument &getPercussion(int key) const;
};

inline int FmInstrumentBank::getFirstPercussionKey() const
{
    return firstPercussionKey;
}

#endif
