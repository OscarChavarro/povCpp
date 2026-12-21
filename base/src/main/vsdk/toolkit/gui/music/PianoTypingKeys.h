#ifndef __VSDK_PIANO_TYPING_KEYS__
#define __VSDK_PIANO_TYPING_KEYS__

#include "java/lang/String.h"

class KeyEvent;

/**
The keys of the keyboard of a computer that play the ones of a piano, as the programs of music use them since the
trackers: two rows for each octave, the white keys in the lower one and the black ones in the upper one, from Z for the
first C and from Q for the next one

C++ port of Java's `vsdk.toolkit.gui.music.PianoTypingKeys`.
*/
class PianoTypingKeys
{
  private:
    PianoTypingKeys();

    static char letterOf(int keycode);

  public:
    /// The semitones that they reach over the first C, with it
    static int getSemitoneCount();

    /**
    The semitones from the first C to the key that an event plays, or -1
    */
    static int findSemitone(const KeyEvent &e);

    /**
    What is written in the key that plays a semitone from the first C, or an empty text
    */
    static java::String getLetter(int semitone);
};

#endif
