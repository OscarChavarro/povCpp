#ifndef __VSDK_SAMPLED_INSTRUMENT_MAP__
#define __VSDK_SAMPLED_INSTRUMENT_MAP__

#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/media/music/GeneralMidi.h"

class MidiSequence;

/**
Which file of samples plays each instrument of General MIDI, for a synthesizer
of sampled instruments: the patches of the Gravis UltraSound, or the ones of
Timidity, whose configuration says the same. The names have no extension, and
an empty one is an instrument without a file.

C++ port of Java's `vsdk.toolkit.media.music.synthesis.SampledInstrumentMap`.
*/
class SampledInstrumentMap
{
  private:
    java::String programFiles[GeneralMidi::PROGRAMS];
    java::String percussionFiles[GeneralMidi::KEYS];

    static void addOnce(java::ArrayList<java::String> &files, const java::String &file);

  public:
    /**
    A map without any file
    */
    SampledInstrumentMap();

    const java::String &getProgramFile(int program) const;

    void setProgramFile(int program, const java::String &file);

    /**
    The file of a key of the percussion channel
    */
    const java::String &getPercussionFile(int key) const;

    void setPercussionFile(int key, const java::String &file);

    /**
    Every file of the map, once
    */
    java::ArrayList<java::String> getFiles() const;

    /**
    The files of the instruments that a music plays, once
    */
    java::ArrayList<java::String> getFilesOf(const MidiSequence &sequence) const;
};

#endif
