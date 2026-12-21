#include <cmath>
#include "java/lang/System.h"
#include "java/lang/Thread.h"

#include "vsdk/toolkit/gui/window/VideoDriver.h"
#include "vsdk/toolkit/gui/window/VideoWindow.h"
#include "vsdk/toolkit/gui/window/WindowEventSource.h"

/**
Starts the video driver, which the window owns, and reads its displays
(SDL_VideoInit); nullptr when no driver works.  The text input starts active.
isReady() tells whether it worked.
*/
VideoWindow::VideoWindow(VideoDriver *inDriver)
    : driver(inDriver), ready(false), displays(), created(false), isHiding(false), isDestroying(false), title(), x(0),
      y(0), width(0), height(0), minWidth(0), minHeight(0), windowedX(0), windowedY(0), windowedWidth(0),
      windowedHeight(0), fullscreenModeWidth(0), fullscreenModeHeight(0), windowFlags(0), lastFullscreenFlags(0),
      displayIndex(0), fullscreenDisplay(-1), keyboardFocus(false), pressedKeys(), textInput(true), mouse(), queue(),
      eventSource(nullptr)
{
    if (driver == nullptr)
    {
        return;
    }
    if (!driver->init(*this) || displays.getCount() == 0)
    {
        delete driver;
        driver = nullptr;
        return;
    }
    ready = true;
}

/**
Destroys the window and closes the driver (SDL_VideoQuit).
*/
VideoWindow::~VideoWindow()
{
    setEventSource(nullptr);
    if (driver != nullptr)
    {
        destroyWindow();
        delete driver;
    }
}

/**
SDL_WINDOWPOS_ISUNDEFINED or SDL_WINDOWPOS_ISCENTERED.
*/
bool VideoWindow::isPositionChosen(int position)
{
    return (position & POSITION_MASK) == POSITION_UNDEFINED || (position & POSITION_MASK) == POSITION_CENTERED;
}

/**
The display of the window (SDL_GetWindowDisplayIndex): the one of a chosen
position, the one where it is full screen, the one that holds its center, or
the closest one.
*/
int VideoWindow::getWindowDisplayIndex() const
{
    if (isPositionChosen(x))
    {
        const int index = x & 0xFFFF;
        return index >= displays.getCount() ? 0 : index;
    }
    if (isPositionChosen(y))
    {
        const int index = y & 0xFFFF;
        return index >= displays.getCount() ? 0 : index;
    }
    if (fullscreenDisplay >= 0)
    {
        return fullscreenDisplay;
    }

    return displays.getIndexForPoint(x + width / 2, y + height / 2);
}

VideoDisplay &VideoWindow::getDisplayForWindow()
{
    const int index = getWindowDisplayIndex();
    return displays.get(index >= 0 ? index : 0);
}

/**
FULLSCREEN_VISIBLE of SDL.
*/
bool VideoWindow::isFullscreenVisible() const
{
    return (windowFlags & WINDOW_FULLSCREEN) != 0 && (windowFlags & WINDOW_SHOWN) != 0 &&
           (windowFlags & WINDOW_MINIMIZED) == 0;
}

/**
Creates and shows the window (SDL_CreateWindow): inX and inY may be
POSITION_UNDEFINED or POSITION_CENTERED (plus the index of the display), and
createFlags holds WINDOW_FULLSCREEN or WINDOW_FULLSCREEN_DESKTOP,
WINDOW_BORDERLESS, WINDOW_RESIZABLE and WINDOW_ALLOW_HIGHDPI.
*/
bool VideoWindow::createWindow(const char *inTitle, int inX, int inY, int inW, int inH, int createFlags)
{
    if (!ready || created)
    {
        return false;
    }
    if (inW < 1)
    {
        inW = 1;
    }
    if (inH < 1)
    {
        inH = 1;
    }
    if (inW > 16384 || inH > 16384)
    {
        return false;
    }

    x = inX;
    y = inY;
    width = inW;
    height = inH;
    minWidth = 0;
    minHeight = 0;
    fullscreenModeWidth = 0;
    fullscreenModeHeight = 0;
    windowFlags = 0;
    if (isPositionChosen(inX) || isPositionChosen(inY))
    {
        int boundsX, boundsY, boundsW, boundsH;
        getDisplayBounds(getWindowDisplayIndex(), boundsX, boundsY, boundsW, boundsH);
        if (isPositionChosen(inX))
        {
            x = boundsX + (boundsW - inW) / 2;
        }
        if (isPositionChosen(inY))
        {
            y = boundsY + (boundsH - inH) / 2;
        }
    }
    windowedX = x;
    windowedY = y;
    windowedWidth = width;
    windowedHeight = height;

    if ((createFlags & WINDOW_FULLSCREEN) != 0)
    {
        VideoDisplay &display = getDisplayForWindow();
        int boundsX = display.getX();
        int boundsY = display.getY();
        int boundsW = display.getCurrentMode().getWidth();
        int boundsH = display.getCurrentMode().getHeight();

        // For real fullscreen we might switch the resolution, so get width and
        // height from the closest supported mode
        if ((createFlags & WINDOW_FULLSCREEN_DESKTOP) != WINDOW_FULLSCREEN_DESKTOP &&
            (boundsW != inW || boundsH != inH))
        {
            const int closest = VideoDisplays::getClosestMode(*driver, display, inW, inH, 0);
            if (closest >= 0)
            {
                boundsW = display.getMode(closest).getWidth();
                boundsH = display.getMode(closest).getHeight();
            }
        }
        fullscreenModeWidth = boundsW;
        fullscreenModeHeight = boundsH;
        x = boundsX;
        y = boundsY;
        width = boundsW;
        height = boundsH;
    }

    windowFlags = (createFlags & CREATE_FLAGS) | WINDOW_HIDDEN;
    lastFullscreenFlags = windowFlags;
    isHiding = false;
    isDestroying = false;
    displayIndex = getWindowDisplayIndex();
    created = true;

    if (!driver->createWindow(*this))
    {
        destroyWindow();
        return false;
    }
    windowFlags &= ~WINDOW_MINIMIZED;
    if (inTitle != nullptr)
    {
        setWindowTitle(inTitle);
    }
    finishWindowCreation(createFlags);

    // If the window was created fullscreen, make sure the mode code matches
    updateFullscreenMode(isFullscreenVisible());
    return true;
}

void VideoWindow::finishWindowCreation(int createFlags)
{
    if ((createFlags & WINDOW_FULLSCREEN) != 0)
    {
        setWindowFullscreen(createFlags);
    }
    if ((createFlags & WINDOW_HIDDEN) == 0 && (windowFlags & WINDOW_SHOWN) == 0)
    {
        // SDL_ShowWindow
        driver->showWindow(*this);
        sendWindowEvent(WindowEvent::WINDOW_SHOWN, 0, 0);
    }
}

/**
Hides and destroys the window, and gives the desktop its mode back (SDL_DestroyWindow).
*/
void VideoWindow::destroyWindow()
{
    if (!created)
    {
        return;
    }
    isDestroying = true;
    hideWindow();
    if (keyboardFocus)
    {
        setKeyboardFocus(false);
    }
    if (mouse.hasFocus())
    {
        setMouseFocus(false);
    }
    driver->destroyWindow(*this);
    fullscreenDisplay = -1;
    created = false;
    title = java::String();
}

void VideoWindow::hideWindow()
{
    if ((windowFlags & WINDOW_SHOWN) == 0)
    {
        return;
    }
    isHiding = true;
    updateFullscreenMode(false);
    driver->hideWindow(*this);
    isHiding = false;
    sendWindowEvent(WindowEvent::WINDOW_HIDDEN, 0, 0);
}

void VideoWindow::minimizeWindow()
{
    if ((windowFlags & WINDOW_MINIMIZED) != 0 || !driver->canMinimize())
    {
        return;
    }
    updateFullscreenMode(false);
    driver->minimizeWindow(*this);
}

/**
The title of the window, in UTF-8 (SDL_SetWindowTitle).
*/
void VideoWindow::setWindowTitle(const char *inTitle)
{
    if (!created)
    {
        return;
    }
    title = inTitle != nullptr ? inTitle : "";
    driver->setWindowTitle(*this, title.c_str());
}

/**
The icon of the window: iconWidth x iconHeight pixels 0xAARRGGBB (SDL_SetWindowIcon with an ARGB8888 surface).
*/
void VideoWindow::setWindowIcon(const unsigned int *argb, int iconWidth, int iconHeight)
{
    if (created && argb != nullptr)
    {
        driver->setWindowIcon(*this, argb, iconWidth, iconHeight);
    }
}

/**
The smallest size of a resizable window (SDL_SetWindowMinimumSize).
*/
void VideoWindow::setWindowMinimumSize(int inMinW, int inMinH)
{
    if (!created || inMinW <= 0 || inMinH <= 0)
    {
        return;
    }
    minWidth = inMinW;
    minHeight = inMinH;
    if ((windowFlags & WINDOW_FULLSCREEN) == 0)
    {
        driver->setWindowMinimumSize(*this);
        // Ensure that window is not smaller than minimal size
        setWindowSize(width > minWidth ? width : minWidth, height > minHeight ? height : minHeight);
    }
}

/**
The size of the window when it is not full screen (SDL_SetWindowSize).
*/
void VideoWindow::setWindowSize(int inW, int inH)
{
    if (!created || inW <= 0 || inH <= 0)
    {
        return;
    }
    if (minWidth != 0 && inW < minWidth)
    {
        inW = minWidth;
    }
    if (minHeight != 0 && inH < minHeight)
    {
        inH = minHeight;
    }
    windowedWidth = inW;
    windowedHeight = inH;
    if ((windowFlags & WINDOW_FULLSCREEN) != 0)
    {
        if (isFullscreenVisible() && (windowFlags & WINDOW_FULLSCREEN_DESKTOP) != WINDOW_FULLSCREEN_DESKTOP)
        {
            lastFullscreenFlags = 0;
            updateFullscreenMode(true);
        }
    }
    else
    {
        width = inW;
        height = inH;
        driver->setWindowSize(*this);
        if (width == inW && height == inH)
        {
            // We didn't get a SDL_WINDOWEVENT_RESIZED event (by design)
            onWindowResized();
        }
    }
}

/**
Full screen (WINDOW_FULLSCREEN or WINDOW_FULLSCREEN_DESKTOP) or not (0) (SDL_SetWindowFullscreen).
*/
bool VideoWindow::setWindowFullscreen(int fullscreenFlags)
{
    if (!created)
    {
        return false;
    }
    fullscreenFlags &= FULLSCREEN_MASK;
    if (fullscreenFlags == (windowFlags & FULLSCREEN_MASK))
    {
        return true;
    }

    // clear the previous flags and OR in the new ones
    const int oldFlags = windowFlags & FULLSCREEN_MASK;
    windowFlags &= ~FULLSCREEN_MASK;
    windowFlags |= fullscreenFlags;
    if (updateFullscreenMode(isFullscreenVisible()) == 0)
    {
        return true;
    }
    windowFlags &= ~FULLSCREEN_MASK;
    windowFlags |= oldFlags;
    return false;
}

/**
The mode of the display for the full screen window (SDL_GetWindowDisplayMode): the desktop, or the closest mode to
its size.
*/
bool VideoWindow::getWindowDisplayMode(int &modeW, int &modeH, int &refreshRate, int &index)
{
    VideoDisplay &display = getDisplayForWindow();
    const int fullscreenW = fullscreenModeWidth != 0 ? fullscreenModeWidth : windowedWidth;
    const int fullscreenH = fullscreenModeHeight != 0 ? fullscreenModeHeight : windowedHeight;

    if ((windowFlags & WINDOW_FULLSCREEN_DESKTOP) == WINDOW_FULLSCREEN_DESKTOP)
    {
        index = VideoDisplay::DESKTOP;
        modeW = display.getDesktopMode().getWidth();
        modeH = display.getDesktopMode().getHeight();
        refreshRate = display.getDesktopMode().getRefreshRate();
        return true;
    }
    index = VideoDisplays::getClosestMode(*driver, display, fullscreenW, fullscreenH, 0);
    if (index < 0)
    {
        return false;
    }
    modeW = display.getMode(index).getWidth();
    modeH = display.getMode(index).getHeight();
    refreshRate = display.getMode(index).getRefreshRate();
    return true;
}

/**
Puts the window in full screen or takes it out, with the mode of the display
it needs (SDL_UpdateFullscreenMode); 0, or -1 when the mode cannot be set.
*/
int VideoWindow::updateFullscreenMode(bool fullscreen)
{
    // if we are in the process of hiding don't go back to fullscreen
    if (isHiding && fullscreen)
    {
        return 0;
    }

    const int index = getWindowDisplayIndex();
    VideoDisplay &display = displays.get(index >= 0 ? index : 0);

    // See if anything needs to be done now
    if ((fullscreenDisplay == index) == fullscreen &&
        (lastFullscreenFlags & FULLSCREEN_MASK) == (windowFlags & FULLSCREEN_MASK))
    {
        return 0;
    }

    int modeW, modeH, refreshRate, modeIndex;
    if (fullscreen && getWindowDisplayMode(modeW, modeH, refreshRate, modeIndex))
    {
        const bool resized = width != modeW || height != modeH;

        // only do the mode change if we want exclusive fullscreen
        if ((windowFlags & WINDOW_FULLSCREEN_DESKTOP) != WINDOW_FULLSCREEN_DESKTOP)
        {
            if (!VideoDisplays::setMode(*driver, display, modeW, modeH, refreshRate, false))
            {
                return -1;
            }
        }
        else if (!VideoDisplays::setMode(*driver, display, 0, 0, 0, true))
        {
            return -1;
        }
        driver->setWindowFullscreen(*this, display, true);
        fullscreenDisplay = index;

        // Generate a mode change event here
        if (resized)
        {
            sendWindowEvent(WindowEvent::WINDOW_RESIZED, modeW, modeH);
        }
        else
        {
            onWindowResized();
        }
        restoreMousePosition();
        lastFullscreenFlags = windowFlags;
        return 0;
    }

    // Nope, restore the desktop mode
    VideoDisplays::setMode(*driver, display, 0, 0, 0, true);
    driver->setWindowFullscreen(*this, display, false);
    fullscreenDisplay = -1;

    // Generate a mode change event here
    onWindowResized();

    // Restore the cursor position
    restoreMousePosition();
    lastFullscreenFlags = windowFlags;
    return 0;
}

void VideoWindow::restoreMousePosition()
{
    int mouseX, mouseY;

    mouse.getState(mouseX, mouseY);
    if (mouse.hasFocus())
    {
        warpMouseInWindow(mouseX, mouseY);
    }
}

/**
The grab of the mouse follows the focus and the relative mode (SDL_UpdateWindowGrab).
*/
void VideoWindow::updateWindowGrab()
{
    const bool mouseGrabbed = (windowFlags & WINDOW_INPUT_FOCUS) != 0 &&
        (mouse.isRelativeMode() || (windowFlags & WINDOW_MOUSE_GRABBED) != 0);
    driver->setWindowGrab(*this, mouseGrabbed);
}

/**
The pixels of the window, which the caller owns, or nullptr when there is no window.
*/
WindowSurface *VideoWindow::createSurface()
{
    return created ? driver->createSurface(*this) : nullptr;
}

/**
A change of the window (SDL_SendWindowEvent): updates the flags and the size,
does what follows from it, and posts the event, unless nothing changed.  The
close of the window posts a quit after it.
*/
void VideoWindow::sendWindowEvent(int windowEvent, int data1, int data2)
{
    if (!created)
    {
        return;
    }
    switch (windowEvent)
    {
        case WindowEvent::WINDOW_SHOWN:
            if ((windowFlags & WINDOW_SHOWN) != 0)
            {
                return;
            }
            windowFlags &= ~(WINDOW_HIDDEN | WINDOW_MINIMIZED);
            windowFlags |= WINDOW_SHOWN;
            onWindowShown();
            break;
        case WindowEvent::WINDOW_HIDDEN:
            if ((windowFlags & WINDOW_SHOWN) == 0)
            {
                return;
            }
            windowFlags &= ~WINDOW_SHOWN;
            windowFlags |= WINDOW_HIDDEN;
            onWindowHidden();
            break;
        case WindowEvent::WINDOW_MOVED:
            if ((data1 & POSITION_MASK) == POSITION_UNDEFINED || (data2 & POSITION_MASK) == POSITION_UNDEFINED)
            {
                return;
            }
            if ((windowFlags & WINDOW_FULLSCREEN) == 0)
            {
                windowedX = data1;
                windowedY = data2;
            }
            if (data1 == x && data2 == y)
            {
                return;
            }
            x = data1;
            y = data2;
            onWindowMoved();
            break;
        case WindowEvent::WINDOW_RESIZED:
            if ((windowFlags & WINDOW_FULLSCREEN) == 0)
            {
                windowedWidth = data1;
                windowedHeight = data2;
            }
            if (data1 == width && data2 == height)
            {
                return;
            }
            width = data1;
            height = data2;
            onWindowResized();
            break;
        case WindowEvent::WINDOW_MINIMIZED:
            if ((windowFlags & WINDOW_MINIMIZED) != 0)
            {
                return;
            }
            windowFlags &= ~WINDOW_MAXIMIZED;
            windowFlags |= WINDOW_MINIMIZED;
            onWindowMinimized();
            break;
        case WindowEvent::WINDOW_MAXIMIZED:
            if ((windowFlags & WINDOW_MAXIMIZED) != 0)
            {
                return;
            }
            windowFlags &= ~WINDOW_MINIMIZED;
            windowFlags |= WINDOW_MAXIMIZED;
            break;
        case WindowEvent::WINDOW_RESTORED:
            if ((windowFlags & (WINDOW_MINIMIZED | WINDOW_MAXIMIZED)) == 0)
            {
                return;
            }
            windowFlags &= ~(WINDOW_MINIMIZED | WINDOW_MAXIMIZED);
            onWindowRestored();
            break;
        case WindowEvent::WINDOW_ENTER:
            if ((windowFlags & WINDOW_MOUSE_FOCUS) != 0)
            {
                return;
            }
            windowFlags |= WINDOW_MOUSE_FOCUS;
            break;
        case WindowEvent::WINDOW_LEAVE:
            if ((windowFlags & WINDOW_MOUSE_FOCUS) == 0)
            {
                return;
            }
            windowFlags &= ~WINDOW_MOUSE_FOCUS;
            break;
        case WindowEvent::WINDOW_FOCUS_GAINED:
            if ((windowFlags & WINDOW_INPUT_FOCUS) != 0)
            {
                return;
            }
            windowFlags |= WINDOW_INPUT_FOCUS;
            onWindowFocusGained();
            break;
        case WindowEvent::WINDOW_FOCUS_LOST:
            if ((windowFlags & WINDOW_INPUT_FOCUS) == 0)
            {
                return;
            }
            windowFlags &= ~WINDOW_INPUT_FOCUS;
            onWindowFocusLost();
            break;
        default:
            break;
    }

    // Fixes queue overflow with resize events that aren't processed
    if (windowEvent == WindowEvent::WINDOW_SIZE_CHANGED)
    {
        queue.removeWindowEvents(WindowEvent::WINDOW_SIZE_CHANGED, true);
    }
    if (windowEvent == WindowEvent::WINDOW_MOVED || windowEvent == WindowEvent::WINDOW_EXPOSED)
    {
        queue.removeWindowEvents(windowEvent, false);
    }
    queue.add(WindowEvent::window(windowEvent, data1, data2));

    if (windowEvent == WindowEvent::WINDOW_CLOSE)
    {
        // This is the last window, so send the quit event
        queue.add(WindowEvent::quit());
    }
}

void VideoWindow::onWindowShown()
{
    onWindowRestored();
}

void VideoWindow::onWindowHidden()
{
    updateFullscreenMode(false);
}

void VideoWindow::onWindowResized()
{
    const int index = getWindowDisplayIndex();

    if (!isDestroying)
    {
        sendWindowEvent(WindowEvent::WINDOW_SIZE_CHANGED, width, height);
        if (index != displayIndex && index != -1)
        {
            displayIndex = index;
            sendWindowEvent(WindowEvent::WINDOW_DISPLAY_CHANGED, displayIndex, 0);
        }
    }
}

void VideoWindow::onWindowMoved()
{
    const int index = getWindowDisplayIndex();

    if (!isDestroying && index != displayIndex && index != -1)
    {
        displayIndex = index;
        sendWindowEvent(WindowEvent::WINDOW_DISPLAY_CHANGED, displayIndex, 0);
    }
}

void VideoWindow::onWindowMinimized()
{
    updateFullscreenMode(false);
}

void VideoWindow::onWindowRestored()
{
    if (isFullscreenVisible())
    {
        updateFullscreenMode(true);
    }
}

void VideoWindow::onWindowFocusGained()
{
    if (mouse.isRelativeMode())
    {
        setMouseFocus(true);
        if (mouse.isRelativeModeWarp())
        {
            warpMouseInWindow(width / 2, height / 2);
        }
    }
    updateWindowGrab();
}

void VideoWindow::onWindowFocusLost()
{
    updateWindowGrab();
    if (shouldMinimizeOnFocusLoss())
    {
        minimizeWindow();
    }
}

/**
Real fullscreen windows minimize on focus loss so the desktop video mode is restored.
*/
bool VideoWindow::shouldMinimizeOnFocusLoss() const
{
    if ((windowFlags & WINDOW_FULLSCREEN) == 0 || isDestroying)
    {
        return false;
    }
    return (windowFlags & WINDOW_FULLSCREEN_DESKTOP) != WINDOW_FULLSCREEN_DESKTOP;
}

/**
The window gets or loses the keyboard (SDL_SetKeyboardFocus): the keys that are down go up when it loses it.
*/
void VideoWindow::setKeyboardFocus(bool focused)
{
    if (keyboardFocus && !focused)
    {
        resetKeyboard();
        sendWindowEvent(WindowEvent::WINDOW_FOCUS_LOST, 0, 0);
    }
    keyboardFocus = focused;
    if (keyboardFocus)
    {
        sendWindowEvent(WindowEvent::WINDOW_FOCUS_GAINED, 0, 0);
    }
}

void VideoWindow::resetKeyboard()
{
    for (int key = 0; key < KEYS; ++key)
    {
        sendKeyboardKey(false, key);
    }
}

/**
The modifiers that are down, as the masks of the KeyEvent of VITRAL.
*/
int VideoWindow::getModifierMask() const
{
    const int modifiers[][2] = {
        { KeyEvent::KEY_LSHIFT, KeyEvent::MASK_SHIFT | KeyEvent::MASK_LSHIFT },
        { KeyEvent::KEY_RSHIFT, KeyEvent::MASK_SHIFT | KeyEvent::MASK_RSHIFT },
        { KeyEvent::KEY_LCTRL, KeyEvent::MASK_CTRL | KeyEvent::MASK_LCTRL },
        { KeyEvent::KEY_RCTRL, KeyEvent::MASK_CTRL | KeyEvent::MASK_RCTRL },
        { KeyEvent::KEY_LALT, KeyEvent::MASK_ALT | KeyEvent::MASK_LALT },
        { KeyEvent::KEY_RALT, KeyEvent::MASK_ALT | KeyEvent::MASK_RALT },
    };
    int mask = 0;

    for (const int(&modifier)[2] : modifiers)
    {
        mask |= pressedKeys[modifier[0]] ? modifier[1] : 0;
    }
    return mask;
}

/**
The character of a key of VITRAL in the layout of the user, without modifiers, or 0 when it writes none.
*/
unsigned int VideoWindow::getKeyCharacter(int key) const
{
    return driver != nullptr ? driver->getKeyCharacter(key) : static_cast<unsigned int>(KeyEvent::getKeyCharacter(key));
}

/**
A key of VITRAL goes down, again while it repeats, or up, when it was down.
*/
void VideoWindow::sendKeyboardKey(bool pressed, int key)
{
    if (key <= KeyEvent::KEY_NONE || key >= KEYS || (!pressed && !pressedKeys[key]))
    {
        return;
    }
    pressedKeys[key] = pressed;

    const unsigned int character = getKeyCharacter(key);
    KeyEvent event;
    event.keycode = key;
    event.unicodeId = static_cast<char>(character < 128 ? character : 0);
    event.modifierMask = getModifierMask();
    queue.add(WindowEvent::key(pressed, event));
}

/**
Text typed with the keyboard, in UTF-8 (SDL_SendKeyboardText): only the
printable characters, when the text input is active.
*/
void VideoWindow::sendKeyboardText(const char *text)
{
    if (static_cast<unsigned char>(*text) < ' ' || *text == 127)
    {
        return;
    }
    if (textInput)
    {
        queue.add(WindowEvent::textInput(text));
    }
}

/**
The events of text start (SDL_StartTextInput).
*/
void VideoWindow::startTextInput()
{
    textInput = true;
}

/**
The events of text stop, and the pending ones are lost (SDL_StopTextInput).
*/
void VideoWindow::stopTextInput()
{
    if (textInput)
    {
        textInput = false;
        queue.flush(WindowEvent::TEXT_INPUT);
    }
}


void VideoWindow::pumpEventsInternal(bool pushSentinel)
{
    driver->pumpEvents(*this);
    if (eventSource != nullptr)
    {
        eventSource->pump(*this);
    }
    if (pushSentinel)
    {
        queue.add(WindowEvent::ofType(WindowEventQueue::SENTINEL));
    }
}

bool VideoWindow::needsPolling() const
{
    return eventSource != nullptr && eventSource->needsPolling();
}

/**
Takes the next event (SDL_PollEvent): the events of the system are read once
per cycle, which ends with false when the events of that reading are taken.
Without an event, tells whether there is one.
*/
bool VideoWindow::pollEvent(WindowEvent *event)
{
    if (queue.getSentinelsPending() == 0)
    {
        pumpEventsInternal(true);
    }
    if (queue.peep(event, true, true) <= 0)
    {
        return false;
    }
    if (event != nullptr)
    {
        return event->getType() != WindowEventQueue::SENTINEL;
    }

    // Need to peek the next event to check for sentinel
    WindowEvent next;
    return !(queue.peep(&next, false, true) == 1 && next.getType() == WindowEventQueue::SENTINEL);
}

int VideoWindow::waitEventTimeoutDevice()
{
    const bool periodicPoll = eventSource != nullptr && eventSource->needsPeriodicPoll();

    for (;;)
    {
        pumpEventsInternal(true);
        if (queue.peep(nullptr, true, false) > 0)
        {
            return 1;
        }
        const int status = driver->waitEventTimeout(*this, periodicPoll ? PERIODIC_POLL_INTERVAL_MS : -1);
        if (status <= 0)
        {
            return status;
        }
    }
}

/**
Waits until there is an event, without taking it (SDL_WaitEvent(NULL)).
*/
bool VideoWindow::waitEvent()
{
    if (queue.getSentinelsPending() == 0)
    {
        pumpEventsInternal(true);
    }
    if (queue.peep(nullptr, true, false) > 0)
    {
        return true;
    }
    if (driver->canWait() && !needsPolling() && created && !isDestroying)
    {
        const int status = waitEventTimeoutDevice();
        if (status >= 0)
        {
            return status > 0;
        }
    }
    for (;;)
    {
        pumpEventsInternal(true);
        if (queue.peep(nullptr, true, false) > 0)
        {
            return true;
        }
        java::Thread::sleep(1);
    }
}
