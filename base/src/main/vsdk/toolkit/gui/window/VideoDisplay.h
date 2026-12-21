#ifndef __VIDEO_DISPLAY__
#define __VIDEO_DISPLAY__

#include "vsdk/toolkit/gui/window/DisplayMode.h"

/**
A display (a monitor), as the SDL_VideoDisplay of SDL 2.0.20: its position on
the desktop, the mode of the desktop, the current mode and the modes it can
take, which the driver reads the first time they are needed.  The screen and
the output are the numbers of the display in its driver (the screen of X and
the XRandR output on X11, 0 without XRandR; the index of the NSScreen on macOS).
*/
class VideoDisplay
{
  public:
    static constexpr int MAX_MODES = 256;

    // The index of the desktop mode in current
    static constexpr int DESKTOP = -1;

  private:
    int x;
    int y;
    DisplayMode desktopMode;

    // The current mode: DESKTOP or a mode of the list, as SDL compares the
    // copies of the modes with their driver data
    int current;

    int screen;
    unsigned long output;

    DisplayMode modes[MAX_MODES];
    int modeCount;
    bool modesRead;

  public:
    VideoDisplay();
    VideoDisplay(int inX, int inY, const DisplayMode &inDesktopMode, int inScreen, unsigned long inOutput);

    int getX() const;
    int getY() const;
    const DisplayMode &getDesktopMode() const;
    const DisplayMode &getCurrentMode() const;
    int getCurrent() const;
    void setCurrent(int index);
    int getScreen() const;
    unsigned long getOutput() const;

    bool areModesRead() const;
    void setModesRead();
    void addMode(const DisplayMode &mode);
    int getModeCount() const;
    const DisplayMode &getMode(int index) const;

    int getClosestMode(int width, int height, int refreshRate) const;
};

inline VideoDisplay::VideoDisplay()
    : x(0), y(0), desktopMode(), current(DESKTOP), screen(0), output(0), modes(), modeCount(0),
      modesRead(false)
{
}

inline VideoDisplay::VideoDisplay(int inX, int inY, const DisplayMode &inDesktopMode, int inScreen,
                                  unsigned long inOutput)
    : x(inX), y(inY), desktopMode(inDesktopMode), current(DESKTOP), screen(inScreen), output(inOutput),
      modes(), modeCount(0), modesRead(false)
{
}

inline int VideoDisplay::getX() const
{
    return x;
}

inline int VideoDisplay::getY() const
{
    return y;
}

inline const DisplayMode &VideoDisplay::getDesktopMode() const
{
    return desktopMode;
}

inline const DisplayMode &VideoDisplay::getCurrentMode() const
{
    return current == DESKTOP ? desktopMode : modes[current];
}

inline int VideoDisplay::getCurrent() const
{
    return current;
}

inline void VideoDisplay::setCurrent(int index)
{
    current = index;
}

inline int VideoDisplay::getScreen() const
{
    return screen;
}

inline unsigned long VideoDisplay::getOutput() const
{
    return output;
}

inline bool VideoDisplay::areModesRead() const
{
    return modesRead;
}

inline void VideoDisplay::setModesRead()
{
    modesRead = true;
}

inline int VideoDisplay::getModeCount() const
{
    return modeCount;
}

inline const DisplayMode &VideoDisplay::getMode(int index) const
{
    return modes[index];
}

#endif
