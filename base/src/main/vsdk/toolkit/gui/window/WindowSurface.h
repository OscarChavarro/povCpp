#ifndef __WINDOW_SURFACE__
#define __WINDOW_SURFACE__

#include "vsdk/toolkit/gui/window/PixelFormat.h"

/**
The pixels of a window of the system, which the program writes (the window framebuffer of SDL 2.0.20:
SDL_CreateWindowFramebuffer and SDL_UpdateWindowSurface).  Each platform has its implementation, which its video
driver creates (VideoDriver::createSurface); the window belongs to the driver and lives longer than the surface.
*/
class WindowSurface
{
  public:
    virtual ~WindowSurface();

    /**
    The format of the pixels; empty when the window cannot be drawn.
    */
    virtual const PixelFormat &getFormat() const = 0;

    /**
    The pixels of the next frame of width x height, which may be written once the system is done with the previous
    frames, or nullptr when the window is gone.  The rows have getPitch() bytes.
    */
    virtual unsigned char *beginFrame(int width, int height) = 0;

    /**
    The bytes of a row of the pixels that beginFrame gave.
    */
    virtual int getPitch() const = 0;

    /**
    Shows the frame written since beginFrame, without waiting for the system.
    */
    virtual void endFrame() = 0;
};

inline WindowSurface::~WindowSurface()
{
}

#endif
