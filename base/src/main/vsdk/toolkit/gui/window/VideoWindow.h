#ifndef __VIDEO_WINDOW__
#define __VIDEO_WINDOW__

#include "java/lang/String.h"
#include "vsdk/toolkit/gui/KeyEvent.h"
#include "vsdk/toolkit/gui/window/VideoDisplays.h"
#include "vsdk/toolkit/gui/window/WindowEventQueue.h"
#include "vsdk/toolkit/gui/window/WindowEventSource.h"
#include "vsdk/toolkit/gui/window/WindowMouse.h"

class VideoDriver;
class WindowSurface;

/**
A window of the desktop with its keyboard, its mouse and its events, as SDL
2.0.20 gives them with SDL_InitSubSystem(SDL_INIT_VIDEO) and one SDL_Window:
the code of SDL_video.c, SDL_mouse.c and SDL_events.c that does not
depend on the system, over a VideoDriver, which the program gets from
NativeVideoDriver.  Each object has its own connection to the system and at
most one window; the functions that the drivers call when they read the events
of the system are public, as the internal functions of SDL.
*/
class VideoWindow
{
  public:
    // The flags of the window (SDL_WindowFlags)
    static constexpr int WINDOW_FULLSCREEN = 0x00000001;
    static constexpr int WINDOW_SHOWN = 0x00000004;
    static constexpr int WINDOW_HIDDEN = 0x00000008;
    static constexpr int WINDOW_BORDERLESS = 0x00000010;
    static constexpr int WINDOW_RESIZABLE = 0x00000020;
    static constexpr int WINDOW_MINIMIZED = 0x00000040;
    static constexpr int WINDOW_MAXIMIZED = 0x00000080;
    static constexpr int WINDOW_MOUSE_GRABBED = 0x00000100;
    static constexpr int WINDOW_INPUT_FOCUS = 0x00000200;
    static constexpr int WINDOW_MOUSE_FOCUS = 0x00000400;
    static constexpr int WINDOW_FULLSCREEN_DESKTOP = WINDOW_FULLSCREEN | 0x00001000;
    static constexpr int WINDOW_ALLOW_HIGHDPI = 0x00002000;

    // The keys of VITRAL: the codes of its KeyEvent
    static constexpr int KEYS = KeyEvent::KEY_SCROLLLOCK + 1;

    // A position that SDL chooses: the center of the display
    static constexpr int POSITION_UNDEFINED = 0x1FFF0000;
    static constexpr int POSITION_CENTERED = 0x2FFF0000;

  private:
    static constexpr int FULLSCREEN_MASK = WINDOW_FULLSCREEN_DESKTOP | WINDOW_FULLSCREEN;
    static constexpr int CREATE_FLAGS = WINDOW_BORDERLESS | WINDOW_RESIZABLE | WINDOW_ALLOW_HIGHDPI;
    static constexpr int POSITION_MASK = 0xFFFF0000;
    static constexpr int PERIODIC_POLL_INTERVAL_MS = 3000;

    VideoDriver *driver;
    bool ready;

    VideoDisplays displays;

    // The window (SDL_Window)
    bool created;
    bool isHiding;
    bool isDestroying;
    java::String title;
    int x;
    int y;
    int width;
    int height;
    int minWidth;
    int minHeight;
    int windowedX;
    int windowedY;
    int windowedWidth;
    int windowedHeight;
    int fullscreenModeWidth;
    int fullscreenModeHeight;
    int windowFlags;
    int lastFullscreenFlags;
    int displayIndex;
    // The display whose fullscreen window it is, or -1
    int fullscreenDisplay;

    // The keyboard
    bool keyboardFocus;
    bool pressedKeys[KEYS];
    bool textInput;

    WindowMouse mouse;

    WindowEventQueue queue;
    WindowEventSource *eventSource;

    static bool isPositionChosen(int position);

    VideoDisplay &getDisplayForWindow();
    bool isFullscreenVisible() const;
    void finishWindowCreation(int createFlags);
    int updateFullscreenMode(bool fullscreen);
    bool getWindowDisplayMode(int &modeW, int &modeH, int &refreshRate, int &index);
    void restoreMousePosition();
    void minimizeWindow();
    void hideWindow();

    void onWindowShown();
    void onWindowHidden();
    void onWindowResized();
    void onWindowMoved();
    void onWindowMinimized();
    void onWindowRestored();
    void onWindowFocusGained();
    void onWindowFocusLost();
    bool shouldMinimizeOnFocusLoss() const;

    void resetKeyboard();

    void pumpEventsInternal(bool pushSentinel);
    int waitEventTimeoutDevice();
    bool needsPolling() const;

  public:
    explicit VideoWindow(VideoDriver *inDriver);
    ~VideoWindow();
    VideoWindow(const VideoWindow &) = delete;
    VideoWindow &operator=(const VideoWindow &) = delete;

    bool isReady() const;

    // The displays
    int getDisplayCount() const;
    bool getDisplayBounds(int index, int &boundsX, int &boundsY, int &boundsW, int &boundsH) const;
    bool getCurrentDisplayMode(int index, int &modeW, int &modeH) const;
    int getWindowDisplayIndex() const;

    // The window
    bool createWindow(const char *inTitle, int inX, int inY, int inW, int inH, int createFlags);
    void destroyWindow();
    bool isCreated() const;
    void setWindowTitle(const char *inTitle);
    void setWindowIcon(const unsigned int *argb, int iconWidth, int iconHeight);
    void setWindowMinimumSize(int inMinW, int inMinH);
    void setWindowSize(int inW, int inH);
    void getWindowSize(int &outW, int &outH) const;
    int getWindowFlags() const;
    bool setWindowFullscreen(int fullscreenFlags);
    WindowSurface *createSurface();

    // The events
    void setEventSource(WindowEventSource *source);
    void pumpEvents();
    bool pollEvent(WindowEvent *event);
    bool peekEvent(WindowEvent &event);
    bool waitEvent();
    bool pushEvent(const WindowEvent &event);

    // The keyboard
    int getModifierMask() const;
    unsigned int getKeyCharacter(int key) const;
    void startTextInput();
    void stopTextInput();
    bool isTextInputActive() const;

    // The mouse
    bool setRelativeMouseMode(bool enabled);
    unsigned int getRelativeMouseState(int &relX, int &relY);
    unsigned int getMouseState(int &outX, int &outY) const;
    void warpMouseInWindow(int warpX, int warpY);

    // For the drivers
    void addDisplay(const VideoDisplay &display);
    VideoDriver &getDriver();
    void flushEvents(int type);
    void updateEventsForDeviceRemoval(int type, int deviceIndex);
    VideoDisplay &getDisplay(int index);
    int getX() const;
    int getY() const;
    int getWindowedWidth() const;
    int getWindowedHeight() const;
    int getMinWidth() const;
    int getMinHeight() const;
    void setWindowRect(int inX, int inY, int inW, int inH);
    void setWindowSizeValue(int inW, int inH);
    void addWindowFlags(int added);
    void updateWindowGrab();
    void sendWindowEvent(int windowEvent, int data1, int data2);
    void setKeyboardFocus(bool focused);
    bool hasKeyboardFocus() const;
    void sendKeyboardKey(bool pressed, int key);
    void sendKeyboardText(const char *text);
    bool isKeyPressed(int key) const;
    void setMouseFocus(bool focused);
    bool hasMouseFocus() const;
    void setLastMousePosition(int inX, int inY);
    bool sendMouseMotion(bool relative, int motionX, int motionY);
    void sendMouseButton(bool pressed, int button);
    void sendMouseWheel(float wheelX, float wheelY);
    bool isRelativeMode() const;
    bool isRelativeModeWarp() const;
};

inline bool VideoWindow::isReady() const
{
    return ready;
}

inline bool VideoWindow::isCreated() const
{
    return created;
}

/**
The size of the window (SDL_GetWindowSize).
*/
inline void VideoWindow::getWindowSize(int &outW, int &outH) const
{
    outW = width;
    outH = height;
}

inline int VideoWindow::getWindowFlags() const
{
    return windowFlags;
}

/**
A source of events besides the window (the joysticks), or nullptr. The source knows the window while it
is the source of the window.
*/
inline void VideoWindow::setEventSource(WindowEventSource *source)
{
    if (source != eventSource)
    {
        if (eventSource != nullptr)
        {
            eventSource->setVideo(nullptr);
        }
        eventSource = source;
        if (eventSource != nullptr)
        {
            eventSource->setVideo(this);
        }
    }
}

/**
UpdateEventsForDeviceRemoval of SDL for the added events of the type (joysticks or game controllers).
*/
inline void VideoWindow::updateEventsForDeviceRemoval(int type, int deviceIndex)
{
    queue.updateForDeviceRemoval(type, deviceIndex);
}

/**
Reads the events of the system, without ending a cycle of pollEvent (SDL_PumpEvents).
*/
inline void VideoWindow::pumpEvents()
{
    pumpEventsInternal(false);
}

/**
The next event without taking it (SDL_PeepEvents with SDL_PEEKEVENT), without reading the system.
*/
inline bool VideoWindow::peekEvent(WindowEvent &event)
{
    return queue.peep(&event, false, false) == 1;
}

/**
Adds an event to the queue (SDL_PushEvent).
*/
inline bool VideoWindow::pushEvent(const WindowEvent &event)
{
    return queue.add(event);
}

inline bool VideoWindow::isTextInputActive() const
{
    return textInput;
}

/**
The motion of the mouse since the last call, and the buttons (SDL_GetRelativeMouseState).
*/
inline unsigned int VideoWindow::getRelativeMouseState(int &relX, int &relY)
{
    return mouse.getRelativeState(relX, relY);
}

/**
The position of the mouse in the window, and the buttons (SDL_GetMouseState).
*/
inline unsigned int VideoWindow::getMouseState(int &outX, int &outY) const
{
    return mouse.getState(outX, outY);
}

/**
The mouse gives only its motion, hidden and held in the focused window (SDL_SetRelativeMouseMode); false when the
driver cannot do it.
*/
inline bool VideoWindow::setRelativeMouseMode(bool enabled)
{
    return mouse.setRelativeMode(*this, enabled);
}

/**
The mouse moves to the place in the window (SDL_WarpMouseInWindow).
*/
inline void VideoWindow::warpMouseInWindow(int warpX, int warpY)
{
    mouse.warp(*this, warpX, warpY);
}

inline int VideoWindow::getDisplayCount() const
{
    return displays.getCount();
}

/**
The place of the display and the size of its current mode (SDL_GetDisplayBounds).
*/
inline bool VideoWindow::getDisplayBounds(int index, int &boundsX, int &boundsY, int &boundsW, int &boundsH) const
{
    return displays.getBounds(index, boundsX, boundsY, boundsW, boundsH);
}

/**
The size of the current mode of the display (SDL_GetCurrentDisplayMode).
*/
inline bool VideoWindow::getCurrentDisplayMode(int index, int &modeW, int &modeH) const
{
    return displays.getCurrentMode(index, modeW, modeH);
}

/**
Adds a display that the driver found (SDL_AddVideoDisplay).
*/
inline void VideoWindow::addDisplay(const VideoDisplay &display)
{
    displays.add(display);
}

inline VideoDriver &VideoWindow::getDriver()
{
    return *driver;
}

/**
Drops the pending events of the type (SDL_FlushEvent).
*/
inline void VideoWindow::flushEvents(int type)
{
    queue.flush(type);
}

inline VideoDisplay &VideoWindow::getDisplay(int index)
{
    return displays.get(index);
}

inline int VideoWindow::getX() const
{
    return x;
}

inline int VideoWindow::getY() const
{
    return y;
}

inline int VideoWindow::getWindowedWidth() const
{
    return windowedWidth;
}

inline int VideoWindow::getWindowedHeight() const
{
    return windowedHeight;
}

inline int VideoWindow::getMinWidth() const
{
    return minWidth;
}

inline int VideoWindow::getMinHeight() const
{
    return minHeight;
}

/**
The place and the size that the system gives to the window.
*/
inline void VideoWindow::setWindowRect(int inX, int inY, int inW, int inH)
{
    x = inX;
    y = inY;
    width = inW;
    height = inH;
}

inline void VideoWindow::setWindowSizeValue(int inW, int inH)
{
    width = inW;
    height = inH;
}

inline void VideoWindow::addWindowFlags(int added)
{
    windowFlags |= added;
}

inline bool VideoWindow::hasKeyboardFocus() const
{
    return keyboardFocus;
}

inline bool VideoWindow::isKeyPressed(int key) const
{
    return key >= 0 && key < KEYS && pressedKeys[key];
}

/**
The mouse enters or leaves the window (SDL_SetMouseFocus).
*/
inline void VideoWindow::setMouseFocus(bool focused)
{
    mouse.setFocus(*this, focused);
}

inline bool VideoWindow::hasMouseFocus() const
{
    return mouse.hasFocus();
}

inline void VideoWindow::setLastMousePosition(int inX, int inY)
{
    mouse.setLastPosition(inX, inY);
}

/**
The mouse moves in the window, to a position or by a motion (SDL_SendMouseMotion); true when an event is posted.
*/
inline bool VideoWindow::sendMouseMotion(bool relative, int motionX, int motionY)
{
    return mouse.sendMotion(*this, relative, motionX, motionY);
}

/**
A button of the mouse goes down or up (SDL_SendMouseButton): the buttons of SDL, from WindowEvent::BUTTON_LEFT.
*/
inline void VideoWindow::sendMouseButton(bool pressed, int button)
{
    mouse.sendButton(*this, pressed, button);
}

/**
The wheel of the mouse turns (SDL_SendMouseWheel): the events have the whole steps.
*/
inline void VideoWindow::sendMouseWheel(float wheelX, float wheelY)
{
    mouse.sendWheel(*this, wheelX, wheelY);
}

inline bool VideoWindow::isRelativeMode() const
{
    return mouse.isRelativeMode();
}

inline bool VideoWindow::isRelativeModeWarp() const
{
    return mouse.isRelativeModeWarp();
}

#endif
