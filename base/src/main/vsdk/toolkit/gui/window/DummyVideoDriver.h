#ifndef __DUMMY_VIDEO_DRIVER__
#define __DUMMY_VIDEO_DRIVER__

#include "vsdk/toolkit/gui/window/VideoDriver.h"

/**
The dummy video driver of SDL 2.0.20 (video/dummy/SDL_nullvideo.c): one display
of 1024x768 and windows that exist only in memory, without events.  It is used
when the video driver is "dummy", as in the tests.
*/
class DummyVideoDriver : public VideoDriver
{
  public:
    DummyVideoDriver();
    ~DummyVideoDriver() override;

    bool init(VideoWindow &video) override;
    void readDisplayModes(VideoDisplay &display) override;
    bool canSetDisplayMode() const override;
    bool setDisplayMode(VideoDisplay &display, const DisplayMode &mode) override;
    bool createWindow(VideoWindow &video) override;
    void destroyWindow(VideoWindow &video) override;
    void setWindowTitle(VideoWindow &video, const char *title) override;
    void setWindowIcon(VideoWindow &video, const unsigned int *argb, int width, int height) override;
    void setWindowMinimumSize(VideoWindow &video) override;
    void setWindowSize(VideoWindow &video) override;
    void showWindow(VideoWindow &video) override;
    void hideWindow(VideoWindow &video) override;
    bool canMinimize() const override;
    void minimizeWindow(VideoWindow &video) override;
    void setWindowFullscreen(VideoWindow &video, const VideoDisplay &display, bool fullscreen) override;
    void setWindowGrab(VideoWindow &video, bool mouseGrabbed) override;
    void pumpEvents(VideoWindow &video) override;
    bool canWait() const override;
    int waitEventTimeout(VideoWindow &video, int timeout) override;
    void showCursor(VideoWindow &video, bool visible) override;
    bool canWarp() const override;
    void warpMouse(VideoWindow &video, int x, int y) override;
    bool setRelativeMouseMode(bool enabled) override;
    WindowSurface *createSurface(VideoWindow &video) override;
};

inline DummyVideoDriver::DummyVideoDriver()
{
}

inline DummyVideoDriver::~DummyVideoDriver()
{
}

#endif
