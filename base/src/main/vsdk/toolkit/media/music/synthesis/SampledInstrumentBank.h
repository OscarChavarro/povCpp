#ifndef __VSDK_SAMPLED_INSTRUMENT_BANK__
#define __VSDK_SAMPLED_INSTRUMENT_BANK__

#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/media/music/GeneralMidi.h"
#include "vsdk/toolkit/media/music/synthesis/SampledInstrumentMap.h"

class SampledInstrument;

/**
The instruments of a synthesizer of samples: the ones that the files of a `SampledInstrumentMap` have. Several programs
may share a file, and so an instrument; the files are given one by one, and a program is silent until its file is there,
so that a music may have only the ones that it plays (`SampledInstrumentMap.getFilesOf`).

C++ port of Java's `vsdk.toolkit.media.music.synthesis.SampledInstrumentBank`.
C++ port note: it owns the instruments.
*/
class SampledInstrumentBank
{
  private:
    SampledInstrumentMap map;
    java::ArrayList<java::String> files;
    java::ArrayList<SampledInstrument *> instruments;
    const SampledInstrument *programs[GeneralMidi::PROGRAMS];
    const SampledInstrument *percussions[GeneralMidi::KEYS];

  public:
    /**
    Without any instrument yet
    */
    explicit SampledInstrumentBank(const SampledInstrumentMap &inMap);
    ~SampledInstrumentBank();

    SampledInstrumentBank(const SampledInstrumentBank &) = delete;
    SampledInstrumentBank &operator=(const SampledInstrumentBank &) = delete;

    const SampledInstrumentMap &getMap() const;

    bool hasFile(const java::String &file) const;

    /**
    The instrument of a file of the map, which had none
    */
    void addInstrument(const java::String &file, SampledInstrument *instrument);

    int getInstrumentCount() const;

    /**
    The file of an instrument, in the order in which they were added
    */
    const java::String &getFile(int index) const;

    const SampledInstrument &getInstrument(int index) const;

    /**
    The instrument of a program, or null
    */
    const SampledInstrument *getProgram(int program) const;

    /**
    The instrument of a key of the percussion channel, or null
    */
    const SampledInstrument *getPercussion(int key) const;
};

inline const SampledInstrumentMap &SampledInstrumentBank::getMap() const
{
    return map;
}

inline const SampledInstrument *SampledInstrumentBank::getProgram(int program) const
{
    return programs[program];
}

inline const SampledInstrument *SampledInstrumentBank::getPercussion(int key) const
{
    return percussions[key];
}

#endif
