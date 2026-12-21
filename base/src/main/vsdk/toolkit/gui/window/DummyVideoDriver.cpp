#include "vsdk/toolkit/gui/window/DummyVideoDriver.h"
#include "vsdk/toolkit/gui/window/VideoDisplay.h"
#include "vsdk/toolkit/gui/window/VideoWindow.h"

/**
One display of 1024x768 (DUMMY_VideoInit and SDL_AddBasicVideoDisplay), without a list of modes.
*/
bool DummyVideoDriver::init(VideoWindow &video)
{
    video.addDisplay(VideoDisplay(0, 0, DisplayMode(1024, 768, 0, 0), 0, 0));
    return true;
}

void DummyVideoDriver::readDisplayModes(VideoDisplay &display)
{
}

bool DummyVideoDriver::canSetDisplayMode() const
{
    return false;
}

bool DummyVideoDriver::setDisplayMode(VideoDisplay &display, const DisplayMode &mode)
{
    return false;
}

bool DummyVideoDriver::createWindow(VideoWindow &video)
{
    return true;
}

void DummyVideoDriver::destroyWindow(VideoWindow &video)
{
}

void DummyVideoDriver::setWindowTitle(VideoWindow &video, const char *title)
{
}

void DummyVideoDriver::setWindowIcon(VideoWindow &video, const unsigned int *argb, int width, int height)
{
}

void DummyVideoDriver::setWindowMinimumSize(VideoWindow &video)
{
}

void DummyVideoDriver::setWindowSize(VideoWindow &video)
{
}

void DummyVideoDriver::showWindow(VideoWindow &video)
{
}

void DummyVideoDriver::hideWindow(VideoWindow &video)
{
}

bool DummyVideoDriver::canMinimize() const
{
    return false;
}

void DummyVideoDriver::minimizeWindow(VideoWindow &video)
{
}

void DummyVideoDriver::setWindowFullscreen(VideoWindow &video, const VideoDisplay &display, bool fullscreen)
{
}

void DummyVideoDriver::setWindowGrab(VideoWindow &video, bool mouseGrabbed)
{
}

void DummyVideoDriver::pumpEvents(VideoWindow &video)
{
}

bool DummyVideoDriver::canWait() const
{
    return false;
}

int DummyVideoDriver::waitEventTimeout(VideoWindow &video, int timeout)
{
    return -1;
}

void DummyVideoDriver::showCursor(VideoWindow &video, bool visible)
{
}

bool DummyVideoDriver::canWarp() const
{
    return false;
}

void DummyVideoDriver::warpMouse(VideoWindow &video, int x, int y)
{
}

bool DummyVideoDriver::setRelativeMouseMode(bool enabled)
{
    return false;
}

WindowSurface *DummyVideoDriver::createSurface(VideoWindow &video)
{
    return nullptr;
}
