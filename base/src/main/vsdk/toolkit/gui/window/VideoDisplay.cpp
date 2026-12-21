#include "vsdk/toolkit/gui/window/VideoDisplay.h"

/**
Adds a mode in the order of SDL (SDL_AddDisplayMode), unless it is already
there or the list is full.
*/
void VideoDisplay::addMode(const DisplayMode &mode)
{
    int at = 0;

    if (modeCount >= MAX_MODES)
    {
        return;
    }
    while (at < modeCount && DisplayMode::compare(modes[at], mode) < 0)
    {
        at++;
    }
    if (at < modeCount && DisplayMode::compare(modes[at], mode) == 0)
    {
        return;
    }
    for (int i = modeCount; i > at; i--)
    {
        modes[i] = modes[i - 1];
    }
    modes[at] = mode;
    modeCount++;
    if (current >= at)
    {
        current++;
    }
}

/**
The index of the smallest mode that holds width x height, the fastest of that
size that is as fast as refreshRate (the desktop when 0), as
SDL_GetClosestDisplayModeForDisplay; -1 when there is none.
*/
int VideoDisplay::getClosestMode(int width, int height, int refreshRate) const
{
    const int targetRefreshRate = refreshRate != 0 ? refreshRate : desktopMode.getRefreshRate();
    int match = -1;

    for (int i = 0; i < modeCount; ++i)
    {
        const DisplayMode &mode = modes[i];

        if (mode.getWidth() != 0 && mode.getWidth() < width)
        {
            // Out of sorted modes large enough here
            break;
        }
        if (mode.getHeight() != 0 && mode.getHeight() < height)
        {
            if (mode.getWidth() != 0 && mode.getWidth() == width)
            {
                // Out of sorted modes large enough here
                break;
            }
            // Wider, but not tall enough, due to a different aspect ratio:
            // closer modes may still follow
            continue;
        }
        if (match < 0 || mode.getWidth() < modes[match].getWidth() || mode.getHeight() < modes[match].getHeight())
        {
            match = i;
            continue;
        }
        if (mode.getRefreshRate() != modes[match].getRefreshRate())
        {
            // Sorted highest refresh to lowest
            if (mode.getRefreshRate() >= targetRefreshRate)
            {
                match = i;
            }
        }
    }
    return match;
}
