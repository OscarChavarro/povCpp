#ifndef __VSDK_GENERAL_MIDI__
#define __VSDK_GENERAL_MIDI__

#include "java/lang/String.h"

/**
What the numbers of a MIDI sequence mean in General MIDI (level 1): the
instrument of each program, the percussion of each key of the channel 9 (the
tenth one), and the values of a channel before any event
changes them. `MidiEventController` has the controllers.

The programs, the keys and the channels are counted from 0, as the bytes of
the events; the lists of General MIDI count the programs and the channels
from 1.

C++ port of Java's `vsdk.toolkit.media.music.GeneralMidi`.
*/
class GeneralMidi
{
  public:
    static constexpr int CHANNELS = 16;
    static constexpr int PROGRAMS = 128;
    static constexpr int KEYS = 128;
    /// The channel whose keys are percussion instruments
    static constexpr int PERCUSSION_CHANNEL = 9;
    static constexpr int FIRST_PERCUSSION_KEY = 35;
    static constexpr int LAST_PERCUSSION_KEY = 81;
    static constexpr int DEFAULT_VOLUME = 100;
    static constexpr int CENTERED_PAN = 64;
    static constexpr int FULL_EXPRESSION = 127;
    static constexpr int LAST_VALUE = 127;
    /// The bend of a wheel that is not moved, from 0 to 16383
    static constexpr int CENTERED_BEND = 8192;
    /// The semitones that the pitch bend moves at most, up or down
    static constexpr int BEND_RANGE = 2;

  private:
    GeneralMidi();

  public:
    /**
    The instrument of a program, from 0
    */
    static java::String getProgramName(int program);

    /**
    The percussion instrument of a key of PERCUSSION_CHANNEL, or an empty name
    */
    static java::String getPercussionName(int key);

    /**
    The note of a key with its octave: C4, the middle C, is the key 60
    */
    static java::String getNoteName(int key);

    /**
    The name of a key of a channel: its note, or its percussion instrument
    */
    static java::String getKeyName(int channel, int key);

    /**
    Whether a key is a black one of the keyboard of a piano
    */
    static bool isBlackKey(int key);
};

#endif
