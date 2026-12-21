#ifndef __WINDOW_MOUSE__
#define __WINDOW_MOUSE__

class VideoWindow;

/**
The mouse of a window (SDL_mouse.c of SDL 2.0.20): its focus, its position,
its buttons, its wheels and its relative mode, which hides it and gives only
its motion.  The window (VideoWindow) owns it and gives itself to each call.
*/
class WindowMouse
{
  private:
    bool focus;
    int x;
    int y;
    int lastX;
    int lastY;
    int xdelta;
    int ydelta;
    bool hasPosition;
    bool relativeMode;
    bool relativeModeWarp;
    unsigned int buttonState;
    float accumulatedWheelX;
    float accumulatedWheelY;

    void updateCursor(VideoWindow &video);
    bool updateFocus(VideoWindow &video, int mouseXIn, int mouseYIn, bool sendMotion);
    bool privateSendMotion(VideoWindow &video, bool relative, int motionX, int motionY);

  public:
    WindowMouse();

    void setFocus(VideoWindow &video, bool focused);
    bool sendMotion(VideoWindow &video, bool relative, int motionX, int motionY);
    void sendButton(VideoWindow &video, bool pressed, int button);
    void sendWheel(VideoWindow &video, float wheelX, float wheelY);
    void warp(VideoWindow &video, int warpX, int warpY);
    bool setRelativeMode(VideoWindow &video, bool enabled);

    unsigned int getRelativeState(int &relX, int &relY);
    unsigned int getState(int &outX, int &outY) const;
    bool hasFocus() const;
    void setLastPosition(int inX, int inY);
    bool isRelativeMode() const;
    bool isRelativeModeWarp() const;
};

/**
The motion of the mouse since the last call, and the buttons (SDL_GetRelativeMouseState).
*/
inline unsigned int WindowMouse::getRelativeState(int &relX, int &relY)
{
    relX = xdelta;
    relY = ydelta;
    xdelta = 0;
    ydelta = 0;
    return buttonState;
}

/**
The position of the mouse in the window, and the buttons (SDL_GetMouseState).
*/
inline unsigned int WindowMouse::getState(int &outX, int &outY) const
{
    outX = x;
    outY = y;
    return buttonState;
}

inline bool WindowMouse::hasFocus() const
{
    return focus;
}

/**
The last position, as the drivers know it when the mouse enters the window.
*/
inline void WindowMouse::setLastPosition(int inX, int inY)
{
    lastX = inX;
    lastY = inY;
}

inline bool WindowMouse::isRelativeMode() const
{
    return relativeMode;
}

inline bool WindowMouse::isRelativeModeWarp() const
{
    return relativeModeWarp;
}

#endif
