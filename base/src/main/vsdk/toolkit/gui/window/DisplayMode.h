#ifndef __DISPLAY_MODE__
#define __DISPLAY_MODE__

/**
A mode of a display, as the SDL_DisplayMode of SDL 2.0.20: its size, its
refresh rate and the number of the mode in its driver (the XRandR mode on X11,
0 in the drivers that have none).  All the modes of a
display have the pixel format of its visual.
*/
class DisplayMode
{
  private:
    int width;
    int height;
    int refreshRate;
    unsigned long driverMode;

  public:
    DisplayMode();
    DisplayMode(int inWidth, int inHeight, int inRefreshRate, unsigned long inDriverMode);

    int getWidth() const;
    int getHeight() const;
    int getRefreshRate() const;
    unsigned long getDriverMode() const;

    static int compare(const DisplayMode &a, const DisplayMode &b);
};

inline DisplayMode::DisplayMode()
    : width(0), height(0), refreshRate(0), driverMode(0)
{
}

inline DisplayMode::DisplayMode(int inWidth, int inHeight, int inRefreshRate, unsigned long inDriverMode)
    : width(inWidth), height(inHeight), refreshRate(inRefreshRate), driverMode(inDriverMode)
{
}

inline int DisplayMode::getWidth() const
{
    return width;
}

inline int DisplayMode::getHeight() const
{
    return height;
}

inline int DisplayMode::getRefreshRate() const
{
    return refreshRate;
}

inline unsigned long DisplayMode::getDriverMode() const
{
    return driverMode;
}

/**
The order of the modes of SDL (cmpmodes): the widest first, then the tallest, then the fastest; 0 when they are the
same mode.
*/
inline int DisplayMode::compare(const DisplayMode &a, const DisplayMode &b)
{
    if (a.width != b.width)
    {
        return b.width - a.width;
    }
    if (a.height != b.height)
    {
        return b.height - a.height;
    }
    return b.refreshRate - a.refreshRate;
}

#endif
