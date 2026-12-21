#include "vsdk/toolkit/gui/KeyEvent.h"
#include "vsdk/toolkit/gui/window/WindowEvent.h"

WindowEvent WindowEvent::key(bool down, const KeyEvent &pressedKey)
{
    WindowEvent event(down ? +KEY_DOWN : +KEY_UP);

    event.keyCode = pressedKey.keycode;
    event.character = pressedKey.unicodeId;
    event.modifierMask = pressedKey.modifierMask;
    return event;
}

KeyEvent WindowEvent::getKeyEvent() const
{
    KeyEvent key;

    key.keycode = keyCode;
    key.unicodeId = static_cast<char>(character);
    key.modifierMask = modifierMask;
    return key;
}
