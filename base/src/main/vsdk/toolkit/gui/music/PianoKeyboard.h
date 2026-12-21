#ifndef __VSDK_PIANO_KEYBOARD__
#define __VSDK_PIANO_KEYBOARD__

#include "vsdk/toolkit/gui/music/pianoroll/PianoRollBox.h"

/**
Where the keys of the keyboard of a piano are, from a C to another one, in a rectangle of pixels: as many octaves as fit
with keys that the pointer can take, and never more than seven

C++ port of Java's `vsdk.toolkit.gui.music.PianoKeyboard`.
*/
class PianoKeyboard
{
  public:
    static constexpr int FIRST_KEY = 24;
    static constexpr int LAST_KEY = 108;

  private:
    PianoRollBox box;
    int firstKey;
    int lastKey;
    double keyWidth;

  public:
    /**
    @param key one that is seen, near the middle when not all of them fit
    */
    PianoKeyboard(const PianoRollBox &inBox, int key);

    const PianoRollBox &getBox() const;

    int getFirstKey() const;

    int getLastKey() const;

    /**
    The rectangle of a key between the first one and the last one; the black keys are over the white ones
    */
    PianoRollBox getKeyBox(int key) const;

    /**
    The key at a point, or -1
    */
    int findKey(double x, double y) const;
};

inline const PianoRollBox &PianoKeyboard::getBox() const
{
    return box;
}

inline int PianoKeyboard::getFirstKey() const
{
    return firstKey;
}

inline int PianoKeyboard::getLastKey() const
{
    return lastKey;
}

#endif
