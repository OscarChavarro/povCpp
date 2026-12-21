#include "java/lang/Math.h"
#include "vsdk/toolkit/gui/music/PianoKeyboard.h"
#include "vsdk/toolkit/gui/music/pianoroll/PianoRollBox.h"
#include "vsdk/toolkit/media/music/GeneralMidi.h"

namespace
{

constexpr int KEYS_OF_OCTAVE = 12;
constexpr int WHITE_KEYS_OF_OCTAVE = 7;
constexpr double MINIMUM_KEY_WIDTH = 14.0;
/// The part of a white key that a black one has in each direction
constexpr double BLACK_KEY_WIDTH = 0.62;
constexpr double BLACK_KEY_HEIGHT = 0.62;
/// The white keys before each key of an octave; a black one is over the side of the next one
const int WHITE_KEYS_BEFORE[] = {0, 1, 1, 2, 2, 3, 4, 4, 5, 5, 6, 6};

} // namespace

constexpr int PianoKeyboard::FIRST_KEY;
constexpr int PianoKeyboard::LAST_KEY;

PianoKeyboard::PianoKeyboard(const PianoRollBox &inBox, int key) : box(inBox)
{
    const int whole = (LAST_KEY - FIRST_KEY) / KEYS_OF_OCTAVE;
    const int fitting =
        static_cast<int>(java::Math::floor((box.getWidth() / MINIMUM_KEY_WIDTH - 1.0) / WHITE_KEYS_OF_OCTAVE));
    const int octaves = java::Math::max(1, java::Math::min(whole, fitting));
    const int octave = (key - FIRST_KEY) / KEYS_OF_OCTAVE - (octaves - 1) / 2;
    firstKey = FIRST_KEY + KEYS_OF_OCTAVE * java::Math::max(0, java::Math::min(whole - octaves, octave));
    lastKey = firstKey + KEYS_OF_OCTAVE * octaves;
    keyWidth = box.getWidth() / (WHITE_KEYS_OF_OCTAVE * octaves + 1);
}

PianoRollBox PianoKeyboard::getKeyBox(int key) const
{
    const int place = key - firstKey;
    const int before = WHITE_KEYS_OF_OCTAVE * (place / KEYS_OF_OCTAVE) + WHITE_KEYS_BEFORE[place % KEYS_OF_OCTAVE];
    const double x = box.getX() + before * keyWidth;
    if (GeneralMidi::isBlackKey(key))
    {
        const double width = BLACK_KEY_WIDTH * keyWidth;
        return PianoRollBox(x - 0.5 * width, box.getY(), width, BLACK_KEY_HEIGHT * box.getHeight());
    }
    return PianoRollBox(x, box.getY(), keyWidth, box.getHeight());
}

int PianoKeyboard::findKey(double x, double y) const
{
    int found = -1;
    for (int key = firstKey; key <= lastKey; key++)
    {
        if ((found < 0 || GeneralMidi::isBlackKey(key)) && getKeyBox(key).contains(x, y))
        {
            found = key;
        }
    }
    return found;
}
