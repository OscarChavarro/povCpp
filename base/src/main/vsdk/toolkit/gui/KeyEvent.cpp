#include "vsdk/toolkit/gui/KeyEvent.h"
/**
The names of the keys, indexed by their codes (from KEY_NONE, 0, to
KEY_SCROLLLOCK, without gaps).
*/
static const char* const KEY_NAMES[] = {
    "KEY_NONE", "KEY_A", "KEY_B", "KEY_C",
    "KEY_D", "KEY_E", "KEY_F", "KEY_G",
    "KEY_H", "KEY_I", "KEY_J", "KEY_K",
    "KEY_L", "KEY_M", "KEY_N", "KEY_O",
    "KEY_P", "KEY_Q", "KEY_R", "KEY_S",
    "KEY_T", "KEY_U", "KEY_V", "KEY_W",
    "KEY_X", "KEY_Y", "KEY_Z", "KEY_a",
    "KEY_b", "KEY_c", "KEY_d", "KEY_e",
    "KEY_f", "KEY_g", "KEY_h", "KEY_i",
    "KEY_j", "KEY_k", "KEY_l", "KEY_m",
    "KEY_n", "KEY_o", "KEY_p", "KEY_q",
    "KEY_r", "KEY_s", "KEY_t", "KEY_u",
    "KEY_v", "KEY_w", "KEY_x", "KEY_y",
    "KEY_z", "KEY_0", "KEY_1", "KEY_2",
    "KEY_3", "KEY_4", "KEY_5", "KEY_6",
    "KEY_7", "KEY_8", "KEY_9", "KEY_NUM0",
    "KEY_NUM1", "KEY_NUM2", "KEY_NUM3", "KEY_NUM4",
    "KEY_NUM5", "KEY_NUM6", "KEY_NUM7", "KEY_NUM8",
    "KEY_NUM9", "KEY_F1", "KEY_F2", "KEY_F3",
    "KEY_F4", "KEY_F5", "KEY_F6", "KEY_F7",
    "KEY_F8", "KEY_F9", "KEY_F10", "KEY_F11",
    "KEY_F12", "KEY_ESC", "KEY_PRINTSCREEN", "KEY_BACKSPACE",
    "KEY_INSERT", "KEY_DELETE", "KEY_PAGEUP", "KEY_PAGEDOWN",
    "KEY_HOME", "KEY_END", "KEY_SPACE", "KEY_LSHIFT",
    "KEY_RSHIFT", "KEY_LALT", "KEY_RALT", "KEY_ALTGR",
    "KEY_LCTRL", "KEY_RCTRL", "KEY_UP", "KEY_DOWN",
    "KEY_LEFT", "KEY_RIGHT", "KEY_NUMSLASH", "KEY_NUMASTERISK",
    "KEY_NUMMINUS", "KEY_NUMPLUS", "KEY_NUMLOCK", "KEY_NUMENTER",
    "KEY_ENTER", "KEY_CAPSLOCK", "KEY_TAB", "KEY_COMMA",
    "KEY_PERIOD", "KEY_NUMPERIOD", "KEY_EQUALS", "KEY_MINUS",
    "KEY_SEMICOLON", "KEY_APOSTROPHE", "KEY_GRAVE",
    "KEY_LEFTBRACKET", "KEY_RIGHTBRACKET", "KEY_BACKSLASH",
    "KEY_NONUSBACKSLASH", "KEY_SLASH", "KEY_NUMEQUALS",
    "KEY_PAUSE", "KEY_SCROLLLOCK"
};

/**
@return the name of the constant of the key code, or "KEY_NONE" for a code
without a key
*/
const char* KeyEvent::getKeyName(int key)
{
    if ( key < 0 || key >= (int)(sizeof(KEY_NAMES) / sizeof(KEY_NAMES[0])) ) {
        return "KEY_NONE";
    }
    return KEY_NAMES[key];
}

/**
The character that a key writes on a US keyboard without modifiers (the
capital letter for the codes of the capital letters), for the events whose
code tells the position of the key and not the character of its layout.
@return the character, or KEY_NONE for a key that writes none and for the keys
of the numeric pad, which depend on the state of Num Lock
*/
char KeyEvent::getKeyCharacter(int key)
{
    if ( key >= KEY_A && key <= KEY_Z ) {
        return (char)('A' + (key - KEY_A));
    }
    if ( key >= KEY_a && key <= KEY_z ) {
        return (char)('a' + (key - KEY_a));
    }
    if ( key >= KEY_0 && key <= KEY_9 ) {
        return (char)('0' + (key - KEY_0));
    }
    switch ( key ) {
      case KEY_SPACE: return ' ';
      case KEY_COMMA: return ',';
      case KEY_PERIOD: return '.';
      case KEY_EQUALS: return '=';
      case KEY_MINUS: return '-';
      case KEY_SEMICOLON: return ';';
      case KEY_APOSTROPHE: return '\'';
      case KEY_GRAVE: return '`';
      case KEY_LEFTBRACKET: return '[';
      case KEY_RIGHTBRACKET: return ']';
      case KEY_BACKSLASH: return '\\';
      case KEY_NONUSBACKSLASH: return '\\';
      case KEY_SLASH: return '/';
      default: return KEY_NONE;
    }
}

