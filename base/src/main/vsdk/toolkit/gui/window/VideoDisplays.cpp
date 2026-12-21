#include "vsdk/toolkit/gui/window/VideoDisplays.h"
#include "vsdk/toolkit/gui/window/VideoDriver.h"

VideoDisplays::VideoDisplays()
    : displays(), count(0)
{
}

/**
Adds a display that the driver found (SDL_AddVideoDisplay).
*/
void VideoDisplays::add(const VideoDisplay &display)
{
    if (count < MAX_DISPLAYS)
    {
        displays[count++] = display;
    }
}

/**
The place of the display and the size of its current mode (SDL_GetDisplayBounds).
*/
bool VideoDisplays::getBounds(int index, int &boundsX, int &boundsY, int &boundsW, int &boundsH) const
{
    if (index < 0 || index >= count)
    {
        return false;
    }
    boundsX = displays[index].getX();
    boundsY = displays[index].getY();
    boundsW = displays[index].getCurrentMode().getWidth();
    boundsH = displays[index].getCurrentMode().getHeight();
    return true;
}

/**
The size of the current mode of the display (SDL_GetCurrentDisplayMode).
*/
bool VideoDisplays::getCurrentMode(int index, int &modeW, int &modeH) const
{
    if (index < 0 || index >= count)
    {
        return false;
    }
    modeW = displays[index].getCurrentMode().getWidth();
    modeH = displays[index].getCurrentMode().getHeight();
    return true;
}

/**
The display that holds the point, or the one whose center is closest to it
(the end of SDL_GetWindowDisplayIndex); -1 without displays.
*/
int VideoDisplays::getIndexForPoint(int pointX, int pointY) const
{
    int closest = -1;
    int closestDistance = 0x7FFFFFFF;

    for (int i = 0; i < count; ++i)
    {
        int boundsX, boundsY, boundsW, boundsH;
        getBounds(i, boundsX, boundsY, boundsW, boundsH);
        if (boundsW > 0 && boundsH > 0 && pointX >= boundsX && pointX <= boundsX + boundsW - 1 &&
            pointY >= boundsY && pointY <= boundsY + boundsH - 1)
        {
            return i;
        }
        const int deltaX = pointX - (boundsX + boundsW / 2);
        const int deltaY = pointY - (boundsY + boundsH / 2);
        const int distance = deltaX * deltaX + deltaY * deltaY;
        if (distance < closestDistance)
        {
            closest = i;
            closestDistance = distance;
        }
    }
    return closest;
}

/**
The modes of the display are read from the driver the first time they are needed (SDL_GetNumDisplayModesForDisplay).
*/
void VideoDisplays::readModes(VideoDriver &driver, VideoDisplay &display)
{
    if (!display.areModesRead())
    {
        driver.readDisplayModes(display);
        display.setModesRead();
    }
}

/**
The index of the mode of the display closest to the size and the refresh rate
(0 means the one of the desktop), or -1 (SDL_GetClosestDisplayModeForDisplay).
*/
int VideoDisplays::getClosestMode(VideoDriver &driver, VideoDisplay &display, int modeW, int modeH, int refreshRate)
{
    readModes(driver, display);
    return display.getClosestMode(modeW, modeH, refreshRate);
}

/**
Sets the mode of the display (SDL_SetDisplayModeForDisplay): the closest one to
the size, or the desktop one.  The driver is not called when the mode is the
current one.
*/
bool VideoDisplays::setMode(VideoDriver &driver, VideoDisplay &display, int modeW, int modeH, int refreshRate,
                            bool desktop)
{
    int target = VideoDisplay::DESKTOP;

    if (!desktop)
    {
        const DisplayMode &current = display.getCurrentMode();
        target = getClosestMode(driver, display, modeW != 0 ? modeW : current.getWidth(),
                                modeH != 0 ? modeH : current.getHeight(),
                                refreshRate != 0 ? refreshRate : current.getRefreshRate());
        if (target < 0)
        {
            return false;
        }
    }
    if (target == display.getCurrent())
    {
        return true;
    }
    if (!driver.canSetDisplayMode())
    {
        return false;
    }
    if (!driver.setDisplayMode(display,
                               target == VideoDisplay::DESKTOP ? display.getDesktopMode() : display.getMode(target)))
    {
        return false;
    }
    display.setCurrent(target);
    return true;
}
