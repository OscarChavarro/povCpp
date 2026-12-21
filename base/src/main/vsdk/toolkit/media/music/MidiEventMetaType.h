#ifndef __VSDK_MIDI_EVENT_META_TYPE__
#define __VSDK_MIDI_EVENT_META_TYPE__

/**
What a meta event of a `MidiEvent` says. The event keeps the number of the ones
that are OTHER (`MidiEvent.getMetaNumber`).

C++ port of Java's `vsdk.toolkit.media.music.MidiEventMetaType`.
C++ port note: the Java enum fields and methods are the members of
`MidiEventMetaTypeUtil` (the convention of the C++ port for Java enums).
*/
enum class MidiEventMetaType
{
    /// The name of its track, as a text
    TRACK_NAME,
    /// The last event of each track
    END_OF_TRACK,
    /// The microseconds of a quarter note from its tick on
    TEMPO,
    /// Any other type: texts, time signatures, key signatures...
    OTHER,
    /// The event is not a meta one
    NONE
};

class MidiEventMetaTypeUtil
{
  private:
    MidiEventMetaTypeUtil();

  public:
    /// The number of constants, as the length of Java's `values()`
    static constexpr int COUNT = 5;

    /**
    The number in the file, or -1 for OTHER and NONE
    */
    static int getNumber(MidiEventMetaType type);

    /**
    The type of a number of a file, or OTHER
    */
    static MidiEventMetaType ofNumber(int number);
};

#endif
