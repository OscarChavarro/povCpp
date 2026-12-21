#include <cmath>

#include "vsdk/toolkit/gui/window/VideoDriver.h"
#include "vsdk/toolkit/gui/window/VideoWindow.h"
#include "vsdk/toolkit/gui/window/WindowEvent.h"
#include "vsdk/toolkit/gui/window/WindowMouse.h"

WindowMouse::WindowMouse()
    : focus(false), x(0), y(0), lastX(0), lastY(0), xdelta(0), ydelta(0), hasPosition(false), relativeMode(false),
      relativeModeWarp(false), buttonState(0), accumulatedWheelX(0.0f), accumulatedWheelY(0.0f)
{
}

/**
SDL_SetCursor(NULL): the cursor of the system, unless the mouse is relative.
*/
void WindowMouse::updateCursor(VideoWindow &video)
{
    video.getDriver().showCursor(video, !relativeMode);
}

/**
The mouse enters or leaves the window (SDL_SetMouseFocus).
*/
void WindowMouse::setFocus(VideoWindow &video, bool focused)
{
    if (focus == focused)
    {
        return;
    }
    if (focus)
    {
        video.sendWindowEvent(WindowEvent::WINDOW_LEAVE, 0, 0);
    }
    focus = focused;
    hasPosition = false;
    if (focus)
    {
        video.sendWindowEvent(WindowEvent::WINDOW_ENTER, 0, 0);
    }
    updateCursor(video);
}

/**
The mouse gets or loses the focus when it enters or leaves the window (SDL_UpdateMouseFocus); false when it is out.
*/
bool WindowMouse::updateFocus(VideoWindow &video, int mouseXIn, int mouseYIn, bool sendMotion)
{
    int w, h;
    video.getWindowSize(w, h);
    const bool inWindow = !(mouseXIn < 0 || mouseYIn < 0 || mouseXIn >= w || mouseYIn >= h);

    if (!inWindow)
    {
        if (focus)
        {
            if (sendMotion)
            {
                privateSendMotion(video, false, mouseXIn, mouseYIn);
            }
            setFocus(video, false);
        }
        return false;
    }
    if (!focus)
    {
        setFocus(video, true);
        if (sendMotion)
        {
            privateSendMotion(video, false, mouseXIn, mouseYIn);
        }
    }
    return true;
}

/**
The mouse moves in the window, to a position or by a motion (SDL_SendMouseMotion); true when an event is posted.
*/
bool WindowMouse::sendMotion(VideoWindow &video, bool relative, int motionX, int motionY)
{
    if (!relative && !updateFocus(video, motionX, motionY, true))
    {
        return false;
    }
    return privateSendMotion(video, relative, motionX, motionY);
}

bool WindowMouse::privateSendMotion(VideoWindow &video, bool relative, int motionX, int motionY)
{
    int w, h;
    video.getWindowSize(w, h);
    int xrel;
    int yrel;

    if (relativeModeWarp)
    {
        const int centerX = w / 2;
        const int centerY = h / 2;
        if (motionX == centerX && motionY == centerY)
        {
            lastX = centerX;
            lastY = centerY;
            return false;
        }
        if ((video.getWindowFlags() & VideoWindow::WINDOW_INPUT_FOCUS) != 0)
        {
            if (video.getDriver().canWarp())
            {
                video.getDriver().warpMouse(video, centerX, centerY);
            }
            else
            {
                privateSendMotion(video, false, centerX, centerY);
            }
        }
    }

    if (relative)
    {
        xrel = motionX;
        yrel = motionY;
        motionX = lastX + xrel;
        motionY = lastY + yrel;
    }
    else
    {
        xrel = motionX - lastX;
        yrel = motionY - lastY;
    }

    if (!hasPosition)
    {
        xrel = 0;
        yrel = 0;
        x = motionX;
        y = motionY;
        hasPosition = true;
    }
    else if (xrel == 0 && yrel == 0)
    {
        // Drop events that don't change state
        return false;
    }

    if (!relativeMode)
    {
        x = motionX;
        y = motionY;
    }
    else
    {
        x += xrel;
        y += yrel;
    }

    // make sure that the pointer finds itself inside the window (the raw
    // motion of the relative mode comes without a window when the mouse is out)
    if (!relative || focus)
    {
        if (x > w - 1)
        {
            x = w - 1;
        }
        if (x < 0)
        {
            x = 0;
        }
        if (y > h - 1)
        {
            y = h - 1;
        }
        if (y < 0)
        {
            y = 0;
        }
    }

    xdelta += xrel;
    ydelta += yrel;
    const bool posted = video.pushEvent(WindowEvent::mouseMotion(static_cast<int>(buttonState), x, y, xrel, yrel));
    if (relative)
    {
        lastX = x;
        lastY = y;
    }
    else
    {
        lastX = motionX;
        lastY = motionY;
    }
    return posted;
}

/**
A button of the mouse goes down or up (SDL_SendMouseButton): the buttons of SDL, from WindowEvent::BUTTON_LEFT.
*/
void WindowMouse::sendButton(VideoWindow &video, bool pressed, int button)
{
    if (button < 1 || button > 32)
    {
        return;
    }

    unsigned int state = buttonState;
    if (pressed)
    {
        state |= 1U << (button - 1);
        updateFocus(video, x, y, true);
    }
    else
    {
        state &= ~(1U << (button - 1));
    }
    if (state == buttonState)
    {
        return;
    }
    buttonState = state;
    video.pushEvent(WindowEvent::mouseButton(pressed, button, x, y));
    if (!pressed)
    {
        updateFocus(video, x, y, true);
    }
}

/**
The wheel of the mouse turns (SDL_SendMouseWheel): the events have the whole steps.
*/
void WindowMouse::sendWheel(VideoWindow &video, float wheelX, float wheelY)
{
    int integralX = 0;
    int integralY = 0;

    setFocus(video, true);
    if (wheelX == 0.0f && wheelY == 0.0f)
    {
        return;
    }

    if ((wheelX > 0.0f && accumulatedWheelX < 0.0f) || (wheelX < 0.0f && accumulatedWheelX > 0.0f))
    {
        accumulatedWheelX = 0.0f;
    }
    accumulatedWheelX += wheelX;
    if (accumulatedWheelX > 0.0f)
    {
        integralX = static_cast<int>(std::floor(accumulatedWheelX));
    }
    else if (accumulatedWheelX < 0.0f)
    {
        integralX = static_cast<int>(std::ceil(accumulatedWheelX));
    }
    accumulatedWheelX -= integralX;

    if ((wheelY > 0.0f && accumulatedWheelY < 0.0f) || (wheelY < 0.0f && accumulatedWheelY > 0.0f))
    {
        accumulatedWheelY = 0.0f;
    }
    accumulatedWheelY += wheelY;
    if (accumulatedWheelY > 0.0f)
    {
        integralY = static_cast<int>(std::floor(accumulatedWheelY));
    }
    else if (accumulatedWheelY < 0.0f)
    {
        integralY = static_cast<int>(std::ceil(accumulatedWheelY));
    }
    accumulatedWheelY -= integralY;

    video.pushEvent(WindowEvent::mouseWheel(integralX, integralY));
}

/**
The mouse moves to the place in the window (SDL_WarpMouseInWindow).
*/
void WindowMouse::warp(VideoWindow &video, int warpX, int warpY)
{
    if (!video.isCreated() || (video.getWindowFlags() & VideoWindow::WINDOW_MINIMIZED) != 0)
    {
        return;
    }
    hasPosition = false;
    if (video.getDriver().canWarp() && (!relativeMode || relativeModeWarp))
    {
        video.getDriver().warpMouse(video, warpX, warpY);
    }
    else
    {
        privateSendMotion(video, false, warpX, warpY);
    }
}

/**
The mouse gives only its motion, hidden and held in the focused window (SDL_SetRelativeMouseMode); false when the
driver cannot do it.
*/
bool WindowMouse::setRelativeMode(VideoWindow &video, bool enabled)
{
    int w, h;
    video.getWindowSize(w, h);
    if (enabled == relativeMode)
    {
        return true;
    }
    if (!enabled && relativeModeWarp)
    {
        relativeModeWarp = false;
    }
    else if (!video.getDriver().setRelativeMouseMode(enabled) && enabled)
    {
        // Fall back to warp mode if native relative mode failed
        if (!video.getDriver().canWarp())
        {
            return false;
        }
        relativeModeWarp = true;
    }
    relativeMode = enabled;
    if (enabled)
    {
        updateCursor(video);
    }
    if (enabled && video.hasKeyboardFocus())
    {
        setFocus(video, true);
        if (relativeModeWarp)
        {
            warp(video, w / 2, h / 2);
        }
    }
    if (video.hasKeyboardFocus())
    {
        video.updateWindowGrab();

        // Put the cursor back to where the application expects it
        if (!enabled)
        {
            warp(video, x, y);
        }
    }
    if (!enabled)
    {
        updateCursor(video);
    }

    // Flush pending mouse motion
    video.flushEvents(WindowEvent::MOUSE_MOTION);
    return true;
}
