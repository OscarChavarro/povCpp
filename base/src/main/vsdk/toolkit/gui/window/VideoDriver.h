#ifndef __VIDEO_DRIVER__
#define __VIDEO_DRIVER__

#include "java/lang/String.h"

class DisplayMode;
class VideoDisplay;
class VideoWindow;
class WindowSurface;

/**
The part of a video driver of SDL 2.0.20 (the functions of SDL_VideoDevice)
that the window uses: the displays and their modes, the operations on the
window, its events and the mouse.  The functions that the driver of SDL does
not have answer false to the canXxx questions, and the window then does what
SDL does without them.

Each window library has its driver (X11 in vitral_xlib, Cocoa in
vitral_cocoa), which the program gets from NativeVideoDriver.
*/
class VideoDriver
{
  public:
    /**
    The driver of the name (the start of SDL_VideoInit): the first one of the comma separated list driverName that
    works (the native driver, or "dummy", in any case; the dummy driver only when it is the whole name), or the native
    driver when the name is empty; nullptr when none works.  createNative gives a new native driver, or nullptr, and
    nativeName is its name.
    */
    static VideoDriver *create(const java::String &driverName, const char *nativeName,
                               VideoDriver *(*createNative)());

    virtual ~VideoDriver();

    /**
    Reads the displays and gives them to the window (VideoInit); false when the driver cannot work.
    */
    virtual bool init(VideoWindow &video) = 0;

    virtual void readDisplayModes(VideoDisplay &display) = 0;
    virtual bool canSetDisplayMode() const = 0;
    virtual bool setDisplayMode(VideoDisplay &display, const DisplayMode &mode) = 0;

    virtual bool createWindow(VideoWindow &video) = 0;
    virtual void destroyWindow(VideoWindow &video) = 0;
    virtual void setWindowTitle(VideoWindow &video, const char *title) = 0;
    virtual void setWindowIcon(VideoWindow &video, const unsigned int *argb, int width, int height) = 0;
    virtual void setWindowMinimumSize(VideoWindow &video) = 0;
    virtual void setWindowSize(VideoWindow &video) = 0;
    virtual void showWindow(VideoWindow &video) = 0;
    virtual void hideWindow(VideoWindow &video) = 0;
    virtual bool canMinimize() const = 0;
    virtual void minimizeWindow(VideoWindow &video) = 0;
    virtual void setWindowFullscreen(VideoWindow &video, const VideoDisplay &display, bool fullscreen) = 0;
    virtual void setWindowGrab(VideoWindow &video, bool mouseGrabbed) = 0;

    /**
    The Unicode character of a key of VITRAL in the layout of the user, without modifiers, or 0 when it writes none.
    Without a driver that knows the layout, the one of a US keyboard.
    */
    virtual unsigned int getKeyCharacter(int key) const;

    virtual void pumpEvents(VideoWindow &video) = 0;
    virtual bool canWait() const = 0;

    /**
    Waits for an event of the system up to timeout ms (-1 forever) and handles it: 1 when it came, 0 when the time
    ran out, -1 on an error (X11_WaitEventTimeout).
    */
    virtual int waitEventTimeout(VideoWindow &video, int timeout) = 0;

    virtual void showCursor(VideoWindow &video, bool visible) = 0;
    virtual bool canWarp() const = 0;
    virtual void warpMouse(VideoWindow &video, int x, int y) = 0;

    /**
    Uses the relative motion of the mouse of the system; false when there is none.
    */
    virtual bool setRelativeMouseMode(bool enabled) = 0;

    /**
    The pixels of the window, which the caller owns, or nullptr when there is no window.
    */
    virtual WindowSurface *createSurface(VideoWindow &video) = 0;
};

inline VideoDriver::~VideoDriver()
{
}

#endif
