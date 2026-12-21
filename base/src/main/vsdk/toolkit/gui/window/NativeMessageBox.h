#ifndef __NATIVE_MESSAGE_BOX__
#define __NATIVE_MESSAGE_BOX__

/**
The message box of the platform, for the errors of a program without a window
(SDL_ShowSimpleMessageBox of SDL 2.0.20).  As NativeVideoDriver, `base` only
declares it and the window library defines `show`.
*/
class NativeMessageBox
{
  public:
    /**
    Shows the message with an OK button and waits until it is closed; false when it could not be shown
    */
    static bool show(const char *title, const char *message);
};

#endif
