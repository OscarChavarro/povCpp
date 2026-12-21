#include "vsdk/toolkit/gui/KeyEvent.h"
#include "vsdk/toolkit/gui/music/PianoTypingKeys.h"

namespace
{

const char *const LOWER_OCTAVE = "ZSXDCVGBHNJM,L.";
const char *const UPPER_OCTAVE = "Q2W3ER5T6Y7UI9O0P";
constexpr int KEYS_OF_OCTAVE = 12;

} // namespace

PianoTypingKeys::PianoTypingKeys()
{
}

int PianoTypingKeys::getSemitoneCount()
{
    return KEYS_OF_OCTAVE + java::String(UPPER_OCTAVE).length();
}

int PianoTypingKeys::findSemitone(const KeyEvent &e)
{
    const char letter = letterOf(e.keycode);
    if (letter == ' ')
    {
        return -1;
    }
    const int upper = java::String(UPPER_OCTAVE).indexOf(letter);
    return upper >= 0 ? KEYS_OF_OCTAVE + upper : java::String(LOWER_OCTAVE).indexOf(letter);
}

java::String PianoTypingKeys::getLetter(int semitone)
{
    if (semitone < 0 || semitone >= getSemitoneCount())
    {
        return "";
    }
    const int index = semitone < KEYS_OF_OCTAVE ? semitone : semitone - KEYS_OF_OCTAVE;
    return java::String(semitone < KEYS_OF_OCTAVE ? LOWER_OCTAVE : UPPER_OCTAVE).substring(index, index + 1);
}

char PianoTypingKeys::letterOf(int keycode)
{
    if (keycode >= KeyEvent::KEY_A && keycode <= KeyEvent::KEY_Z)
    {
        return static_cast<char>('A' + keycode - KeyEvent::KEY_A);
    }
    if (keycode >= KeyEvent::KEY_a && keycode <= KeyEvent::KEY_z)
    {
        return static_cast<char>('A' + keycode - KeyEvent::KEY_a);
    }
    if (keycode >= KeyEvent::KEY_0 && keycode <= KeyEvent::KEY_9)
    {
        return static_cast<char>('0' + keycode - KeyEvent::KEY_0);
    }
    return keycode == KeyEvent::KEY_COMMA ? ',' : keycode == KeyEvent::KEY_PERIOD ? '.' : ' ';
}
