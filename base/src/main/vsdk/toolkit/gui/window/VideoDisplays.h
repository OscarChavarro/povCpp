#ifndef __VIDEO_DISPLAYS__
#define __VIDEO_DISPLAYS__

#include "vsdk/toolkit/gui/window/VideoDisplay.h"

class VideoDriver;

/**
The displays that a video driver reads (the displays of SDL_VideoDevice), the
primary one first, and the changes of their modes.
*/
class VideoDisplays
{
  public:
    static constexpr int MAX_DISPLAYS = 16;

  private:
    VideoDisplay displays[MAX_DISPLAYS];
    int count;

    static void readModes(VideoDriver &driver, VideoDisplay &display);

  public:
    VideoDisplays();

    void add(const VideoDisplay &display);
    int getCount() const;
    VideoDisplay &get(int index);
    bool getBounds(int index, int &boundsX, int &boundsY, int &boundsW, int &boundsH) const;
    bool getCurrentMode(int index, int &modeW, int &modeH) const;
    int getIndexForPoint(int pointX, int pointY) const;

    static int getClosestMode(VideoDriver &driver, VideoDisplay &display, int modeW, int modeH, int refreshRate);
    static bool setMode(VideoDriver &driver, VideoDisplay &display, int modeW, int modeH, int refreshRate,
                        bool desktop);
};

inline int VideoDisplays::getCount() const
{
    return count;
}

inline VideoDisplay &VideoDisplays::get(int index)
{
    return displays[index];
}

#endif
