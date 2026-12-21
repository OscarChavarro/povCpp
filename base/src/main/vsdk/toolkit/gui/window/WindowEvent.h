#ifndef __WINDOW_EVENT__
#define __WINDOW_EVENT__

class KeyEvent;

/**
An event of the window, the keyboard, the mouse or the joysticks, as the
SDL_Event of SDL 2.0.20: the types and the numbers of the window events, the
buttons and the hats have the values of SDL.  The keys
are the events of VITRAL (KeyEvent): the key by its position on a US keyboard,
its character in the layout of the user and the modifiers that are down.
*/
class WindowEvent
{
  public:
    static constexpr int NONE = 0;
    static constexpr int QUIT = 0x100;
    static constexpr int WINDOW = 0x200;
    static constexpr int KEY_DOWN = 0x300;
    static constexpr int KEY_UP = 0x301;
    static constexpr int TEXT_INPUT = 0x303;
    static constexpr int MOUSE_MOTION = 0x400;
    static constexpr int MOUSE_BUTTON_DOWN = 0x401;
    static constexpr int MOUSE_BUTTON_UP = 0x402;
    static constexpr int MOUSE_WHEEL = 0x403;
    static constexpr int JOY_AXIS_MOTION = 0x600;
    static constexpr int JOY_BALL_MOTION = 0x601;
    static constexpr int JOY_HAT_MOTION = 0x602;
    static constexpr int JOY_BUTTON_DOWN = 0x603;
    static constexpr int JOY_BUTTON_UP = 0x604;
    static constexpr int JOY_DEVICE_ADDED = 0x605;
    static constexpr int JOY_DEVICE_REMOVED = 0x606;
    static constexpr int CONTROLLER_AXIS_MOTION = 0x650;
    static constexpr int CONTROLLER_BUTTON_DOWN = 0x651;
    static constexpr int CONTROLLER_BUTTON_UP = 0x652;
    static constexpr int CONTROLLER_DEVICE_ADDED = 0x653;
    static constexpr int CONTROLLER_DEVICE_REMOVED = 0x654;
    static constexpr int CONTROLLER_DEVICE_REMAPPED = 0x655;

    // The events of the window (SDL_WindowEventID)
    static constexpr int WINDOW_SHOWN = 1;
    static constexpr int WINDOW_HIDDEN = 2;
    static constexpr int WINDOW_EXPOSED = 3;
    static constexpr int WINDOW_MOVED = 4;
    static constexpr int WINDOW_RESIZED = 5;
    static constexpr int WINDOW_SIZE_CHANGED = 6;
    static constexpr int WINDOW_MINIMIZED = 7;
    static constexpr int WINDOW_MAXIMIZED = 8;
    static constexpr int WINDOW_RESTORED = 9;
    static constexpr int WINDOW_ENTER = 10;
    static constexpr int WINDOW_LEAVE = 11;
    static constexpr int WINDOW_FOCUS_GAINED = 12;
    static constexpr int WINDOW_FOCUS_LOST = 13;
    static constexpr int WINDOW_CLOSE = 14;
    static constexpr int WINDOW_TAKE_FOCUS = 15;
    static constexpr int WINDOW_DISPLAY_CHANGED = 18;

    // The buttons of the mouse
    static constexpr int BUTTON_LEFT = 1;
    static constexpr int BUTTON_MIDDLE = 2;
    static constexpr int BUTTON_RIGHT = 3;
    static constexpr int BUTTON_X1 = 4;
    static constexpr int BUTTON_X2 = 5;

    // The positions of a hat of a joystick
    static constexpr int HAT_CENTERED = 0;
    static constexpr int HAT_UP = 1;
    static constexpr int HAT_RIGHT = 2;
    static constexpr int HAT_DOWN = 4;
    static constexpr int HAT_LEFT = 8;

    // The UTF-8 text of an event of text, with its terminating 0
    static constexpr int TEXT_SIZE = 32;

  private:
    int type;

    // The event of the window and its data
    int windowEvent;
    int data1;
    int data2;

    // The key of Vitral, its character and the modifiers that are down
    int keyCode;
    int character;
    int modifierMask;
    char text[TEXT_SIZE];

    // The mouse, or the motion of a ball of a joystick
    int x;
    int y;
    int xrel;
    int yrel;
    int button;
    int buttonState;
    int wheelX;
    int wheelY;

    // The joystick, its axis, ball, button or hat, and its value
    int which;
    int index;
    int value;

    explicit WindowEvent(int inType);

    void copyText(const char *source);

  public:
    WindowEvent();

    static WindowEvent quit();

    static WindowEvent ofType(int type);

    static WindowEvent window(int windowEvent, int data1, int data2);

    /**
    A key goes down or up; a key that repeats goes down again.
    */
    static WindowEvent key(bool down, const KeyEvent &pressedKey);

    static WindowEvent textInput(const char *utf8);

    static WindowEvent mouseMotion(int buttonState, int x, int y, int xrel, int yrel);

    static WindowEvent mouseButton(bool down, int button, int x, int y);

    static WindowEvent mouseWheel(int x, int y);

    static WindowEvent joystick(int type, int which, int index, int value);

    static WindowEvent joystickBall(int which, int ball, int xrel, int yrel);

    static WindowEvent joystickDevice(int type, int which);

    int getType() const;

    int getWindowEvent() const;
    int getData1() const;
    int getData2() const;

    KeyEvent getKeyEvent() const;

    const char *getText() const;

    int getX() const;
    int getY() const;
    int getXrel() const;
    int getYrel() const;
    int getButton() const;
    int getButtonState() const;
    int getWheelX() const;
    int getWheelY() const;

    int getWhich() const;
    int getIndex() const;
    int getValue() const;
};

inline WindowEvent::WindowEvent()
    : WindowEvent(NONE)
{
}

inline WindowEvent::WindowEvent(int inType)
    : type(inType), windowEvent(0), data1(0), data2(0), keyCode(0), character(0), modifierMask(0), text(), x(0), y(0),
      xrel(0), yrel(0), button(0), buttonState(0), wheelX(0), wheelY(0), which(0), index(0), value(0)
{
}

/**
Copies the text, cut at a whole UTF-8 character, as SDL_utf8strlcpy.
*/
inline void WindowEvent::copyText(const char *source)
{
    int bytes = 0;
    while (source[bytes] != '\0' && bytes < TEXT_SIZE - 1)
    {
        bytes++;
    }
    if (bytes > 0)
    {
        unsigned char c = static_cast<unsigned char>(source[bytes - 1]);
        if (c >= 0xC0 && c <= 0xF4)
        {
            // A lead byte without its trailing bytes
            bytes--;
        }
        else if (c >= 0x80 && c <= 0xBF)
        {
            for (int i = bytes - 1; i != 0; --i)
            {
                c = static_cast<unsigned char>(source[i]);
                const int trailing = (c >= 0xC0 && c <= 0xDF)   ? 1
                                     : (c >= 0xE0 && c <= 0xEF) ? 2
                                     : (c >= 0xF0 && c <= 0xF4) ? 3
                                                                : 0;
                if (trailing != 0)
                {
                    if (bytes - i != trailing + 1)
                    {
                        bytes = i;
                    }
                    break;
                }
            }
        }
    }
    for (int i = 0; i < bytes; i++)
    {
        text[i] = source[i];
    }
    text[bytes] = '\0';
}

inline WindowEvent WindowEvent::quit()
{
    return WindowEvent(QUIT);
}

/**
An event with only its type, as the sentinels of the queue.
*/
inline WindowEvent WindowEvent::ofType(int type)
{
    return WindowEvent(type);
}

inline WindowEvent WindowEvent::window(int windowEvent, int data1, int data2)
{
    WindowEvent event(WINDOW);
    event.windowEvent = windowEvent;
    event.data1 = data1;
    event.data2 = data2;
    return event;
}

inline WindowEvent WindowEvent::textInput(const char *utf8)
{
    WindowEvent event(TEXT_INPUT);
    event.copyText(utf8);
    return event;
}

inline WindowEvent WindowEvent::mouseMotion(int buttonState, int x, int y, int xrel, int yrel)
{
    WindowEvent event(MOUSE_MOTION);
    event.buttonState = buttonState;
    event.x = x;
    event.y = y;
    event.xrel = xrel;
    event.yrel = yrel;
    return event;
}

inline WindowEvent WindowEvent::mouseButton(bool down, int button, int x, int y)
{
    WindowEvent event(down ? +MOUSE_BUTTON_DOWN : +MOUSE_BUTTON_UP);
    event.button = button;
    event.x = x;
    event.y = y;
    return event;
}

inline WindowEvent WindowEvent::mouseWheel(int x, int y)
{
    WindowEvent event(MOUSE_WHEEL);
    event.wheelX = x;
    event.wheelY = y;
    return event;
}

/**
An event of a joystick or of a game controller: the joystick, and the axis, button or hat with its value.
*/
inline WindowEvent WindowEvent::joystick(int type, int which, int index, int value)
{
    WindowEvent event(type);
    event.which = which;
    event.index = index;
    event.value = value;
    return event;
}

/**
The relative motion of a ball of a joystick, in getXrel and getYrel.
*/
inline WindowEvent WindowEvent::joystickBall(int which, int ball, int xrel, int yrel)
{
    WindowEvent event(JOY_BALL_MOTION);
    event.which = which;
    event.index = ball;
    event.xrel = xrel;
    event.yrel = yrel;
    return event;
}

/**
A joystick or a game controller that came (its index) or went (its instance), or a controller with
a new mapping (its instance).
*/
inline WindowEvent WindowEvent::joystickDevice(int type, int which)
{
    WindowEvent event(type);
    event.which = which;
    return event;
}

inline int WindowEvent::getType() const
{
    return type;
}

inline int WindowEvent::getWindowEvent() const
{
    return windowEvent;
}

inline int WindowEvent::getData1() const
{
    return data1;
}

inline int WindowEvent::getData2() const
{
    return data2;
}

inline const char *WindowEvent::getText() const
{
    return text;
}

inline int WindowEvent::getX() const
{
    return x;
}

inline int WindowEvent::getY() const
{
    return y;
}

inline int WindowEvent::getXrel() const
{
    return xrel;
}

inline int WindowEvent::getYrel() const
{
    return yrel;
}

inline int WindowEvent::getButton() const
{
    return button;
}

inline int WindowEvent::getButtonState() const
{
    return buttonState;
}

/**
The horizontal motion of the wheel: positive to the right.
*/
inline int WindowEvent::getWheelX() const
{
    return wheelX;
}

/**
The vertical motion of the wheel: positive away from the user.
*/
inline int WindowEvent::getWheelY() const
{
    return wheelY;
}

inline int WindowEvent::getWhich() const
{
    return which;
}

inline int WindowEvent::getIndex() const
{
    return index;
}

inline int WindowEvent::getValue() const
{
    return value;
}

#endif
