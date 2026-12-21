#include <gtest/gtest.h>

#include <cstring>

#include "vsdk/toolkit/gui/KeyEvent.h"

/**
C++ port of `java/base/src/test/vsdk/toolkit/gui/KeyEventTest.java`.
The keys of the toolkit, their names and the modifier masks.
*/

TEST(KeyEventTest, given_newEvent_when_created_then_hasNoKeyNoCharacterAndNoModifiers)
{
    // Action
    KeyEvent event;

    // Assert
    EXPECT_EQ(event.keycode, static_cast<int>(KeyEvent::KEY_NONE));
    EXPECT_EQ(static_cast<int>(event.unicodeId), static_cast<int>(KeyEvent::KEY_NONE));
    EXPECT_EQ(event.modifierMask, 0);
}

TEST(KeyEventTest, given_keyCodes_when_namingThem_then_giveTheNamesOfTheirConstants)
{
    // 1. Arrange
    const int keys[] = {KeyEvent::KEY_NONE, KeyEvent::KEY_A, KeyEvent::KEY_z,
        KeyEvent::KEY_0, KeyEvent::KEY_NUM9, KeyEvent::KEY_F12,
        KeyEvent::KEY_ESC, KeyEvent::KEY_SPACE, KeyEvent::KEY_ALTGR,
        KeyEvent::KEY_RIGHT, KeyEvent::KEY_NUMENTER, KeyEvent::KEY_MINUS};
    const char* names[] = {"KEY_NONE", "KEY_A", "KEY_z", "KEY_0", "KEY_NUM9",
        "KEY_F12", "KEY_ESC", "KEY_SPACE", "KEY_ALTGR", "KEY_RIGHT",
        "KEY_NUMENTER", "KEY_MINUS"};

    for ( int i = 0; i < 12; i++ ) {
        // Action / Assert
        EXPECT_STREQ(KeyEvent::getKeyName(keys[i]), names[i]);
    }
}

TEST(KeyEventTest, given_everyKeyCodeAndCodesWithoutKey_when_namingThem_then_namesAreDistinctOrNone)
{
    // 1. Arrange
    const int count = KeyEvent::KEY_SCROLLLOCK + 1;
    const char* names[KeyEvent::KEY_SCROLLLOCK + 1];

    // Action
    for ( int key = KeyEvent::KEY_NONE; key <= KeyEvent::KEY_SCROLLLOCK; key++ ) {
        names[key] = KeyEvent::getKeyName(key);
    }

    // Assert
    // C++ port note: Java counts the names in a set
    int distinct = 0;
    for ( int i = 0; i < count; i++ ) {
        bool repeated = false;
        for ( int j = 0; j < i; j++ ) {
            if ( std::strcmp(names[i], names[j]) == 0 ) {
                repeated = true;
            }
        }
        if ( !repeated ) {
            distinct++;
        }
    }
    EXPECT_EQ(distinct, count);
    EXPECT_STREQ(KeyEvent::getKeyName(KeyEvent::KEY_SCROLLLOCK + 1), "KEY_NONE");
    EXPECT_STREQ(KeyEvent::getKeyName(-1), "KEY_NONE");
}

TEST(KeyEventTest, given_keyCodes_when_askingTheirCharacters_then_areTheOnesOfAUsKeyboard)
{
    // 1. Arrange
    const int keys[] = {KeyEvent::KEY_A, KeyEvent::KEY_z, KeyEvent::KEY_7,
        KeyEvent::KEY_SPACE, KeyEvent::KEY_SEMICOLON, KeyEvent::KEY_APOSTROPHE,
        KeyEvent::KEY_GRAVE, KeyEvent::KEY_LEFTBRACKET, KeyEvent::KEY_RIGHTBRACKET,
        KeyEvent::KEY_BACKSLASH, KeyEvent::KEY_NONUSBACKSLASH, KeyEvent::KEY_SLASH,
        KeyEvent::KEY_MINUS};
    const char characters[] = {'A', 'z', '7', ' ', ';', '\'', '`',
        '[', ']', '\\', '\\', '/', '-'};
    const int keysWithout[] = {KeyEvent::KEY_NONE, KeyEvent::KEY_NUM7, KeyEvent::KEY_NUMEQUALS,
        KeyEvent::KEY_NUMSLASH, KeyEvent::KEY_ENTER, KeyEvent::KEY_PAUSE,
        KeyEvent::KEY_SCROLLLOCK, KeyEvent::KEY_F1};

    for ( int i = 0; i < 13; i++ ) {
        // Action / Assert
        EXPECT_EQ(KeyEvent::getKeyCharacter(keys[i]), characters[i]);
    }
    for ( int i = 0; i < 8; i++ ) {
        // Action / Assert
        EXPECT_EQ((int)KeyEvent::getKeyCharacter(keysWithout[i]), 0);
    }
}

TEST(KeyEventTest, given_modifierMasks_when_combined_then_eachOneIsItsOwnBit)
{
    // 1. Arrange
    const int masks[] = {KeyEvent::MASK_CTRL, KeyEvent::MASK_LCTRL,
        KeyEvent::MASK_RCTRL, KeyEvent::MASK_ALT, KeyEvent::MASK_LALT,
        KeyEvent::MASK_RALT, KeyEvent::MASK_ALTGR, KeyEvent::MASK_SHIFT,
        KeyEvent::MASK_LSHIFT, KeyEvent::MASK_RSHIFT, KeyEvent::MASK_WINKEY};
    int all = 0;

    for ( int i = 0; i < 11; i++ ) {
        // Action / Assert
        EXPECT_EQ(__builtin_popcount(static_cast<unsigned int>(masks[i])), 1);
        EXPECT_EQ(all & masks[i], 0);
        all |= masks[i];
    }
    EXPECT_EQ(all, 0x07FF);
}
