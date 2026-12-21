#ifndef __VSDK_MIDI_EVENT_CONTROLLER__
#define __VSDK_MIDI_EVENT_CONTROLLER__

#include "java/lang/String.h"

/**
What a CONTROL_CHANGE of a `MidiEvent` changes in its channel, with the number
that General MIDI gives it. The event keeps the number of the ones that are
OTHER (its first data number).

C++ port of Java's `vsdk.toolkit.media.music.MidiEventController`.
C++ port note: the Java enum fields and methods are the members of
`MidiEventControllerUtil` (the convention of the C++ port for Java enums).
*/
enum class MidiEventController
{
    BANK,
    MODULATION,
    VOLUME,
    /// From 0 (left) to 127 (right)
    PAN,
    /// A part of the volume, for the changes inside a music
    EXPRESSION,
    BANK_LOW_BITS,
    SUSTAIN_PEDAL,
    SOFT_PEDAL,
    REVERB,
    CHORUS,
    ALL_SOUNDS_OFF,
    RESET_ALL,
    ALL_NOTES_OFF,
    MONO,
    POLY,
    /// Any other controller
    OTHER,
    /// The event does not change a controller
    NONE
};

class MidiEventControllerUtil
{
  private:
    MidiEventControllerUtil();

  public:
    /// The number of constants, as the length of Java's `values()`
    static constexpr int COUNT = 17;

    /**
    The first data number of its events, or -1 for OTHER and NONE
    */
    static int getNumber(MidiEventController controller);

    /**
    Its name in words
    */
    static java::String getLabel(MidiEventController controller);

    /**
    The controller of the first data number of an event, or OTHER
    */
    static MidiEventController ofNumber(int number);
};

#endif
