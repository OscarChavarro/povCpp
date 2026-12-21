#ifndef __NATIVE_VIDEO_DRIVER__
#define __NATIVE_VIDEO_DRIVER__

#include "vsdk/toolkit/gui/window/VideoDriver.h"

/**
The video driver of the platform of the program. `base` only declares it: each
window library defines `create` and `getName` with its own driver, as
`vitral_xlib` for the X Window System and `vitral_cocoa` for macOS, and the
program links one of them (the CMake target `vitral_window` is the one of the
platform), so that its code names none.
*/
class NativeVideoDriver
{
  public:
    /**
    A new driver, owned by the caller (a VideoWindow), or nullptr when it cannot work
    */
    static VideoDriver *create();

    /**
    The name of the driver: "x11" or "cocoa"
    */
    static const char *getName();

    /**
    The driver of the name, or the one of the platform when it is empty (VideoDriver::create)
    */
    static VideoDriver *create(const java::String &driverName);
};

inline VideoDriver *NativeVideoDriver::create(const java::String &driverName)
{
    return VideoDriver::create(driverName, getName(), create);
}

#endif
