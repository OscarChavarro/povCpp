# Native windows

This package is a window of the desktop for the programs that draw their own
pixels, such as a game with a software renderer: the window, its displays, its
keyboard, its mouse and its events, without any GUI toolkit nor OpenGL. The
editors use the toolkits (Xt, GTK, GLFW...) and the programs of OpenGL 4 use
GLFW; this package is not for them.

## Contracts

- `VideoWindow` is the window. It does everything that does not depend on the
  system: the places and the sizes, the full screen, the focus, the state of
  the keys, the relative mode of the mouse and the queue of the events.
- `WindowEvent` is an event. The keys are the `KeyEvent`s of Vitral: the key by
  its position on a US keyboard, its character in the layout of the user and
  the modifiers that are down.
- `WindowEventSource` adds events from other devices, such as the joysticks.
- `WindowSurface` gives the pixels of the window, with their `PixelFormat`:
  `beginFrame()` gives the memory of the next frame and `endFrame()` shows it.
- `VideoDriver` is what each system does. `DummyVideoDriver` has no screen, for
  the tests and for the programs that run without one.
- `NativeVideoDriver` and `NativeMessageBox` are only declared here: the window
  library of the system defines them.

| System | Library | Driver | Pixels |
|---|---|---|---|
| X Window System | `vitral_xlib` (`cpp/xlib`) | `XlibVideoDriver`: Xlib, XKB, XRandR, XInput 2, XIM | `XcbWindowSurface`: XCB with MIT-SHM |
| macOS | `vitral_cocoa` (`cpp/cocoa`) | `CocoaVideoDriver`: AppKit through `CocoaWindowBridge` | `CocoaWindowSurface`: IOSurface and Core Animation |

A program names no system. It links the CMake target `vitral_window`, the
library of the system, and asks for its driver:

```cpp
VideoWindow video(NativeVideoDriver::create(""));
if (video.isReady())
{
    video.createWindow("Title", VideoWindow::POSITION_CENTERED, VideoWindow::POSITION_CENTERED, 640, 480,
                       VideoWindow::WINDOW_RESIZABLE);
}
```

`create()` also takes the names of the drivers, separated by commas: `x11`,
`cocoa` or `dummy`.

## Origin

These classes, and the ones of `cpp/xlib` and `cpp/cocoa` in
`vsdk/toolkit/gui/window`, are an altered version in C++ of a part of the video
layer of SDL 2.0.20: they are not the original software. They keep its
behavior, and the comments name the functions of SDL that they follow. The X11
driver also keeps its environment variables (`SDL_VIDEO_X11_WMCLASS`,
`SDL_VIDEO_X11_LEGACY_FULLSCREEN`, `SDL_VIDEO_X11_NODIRECTCOLOR` and
`SDL_VIDEO_ALLOW_SCREENSAVER`). SDL has the zlib license:

> Simple DirectMedia Layer
> Copyright (C) 1997-2022 Sam Lantinga <slouken@libsdl.org>
>
> This software is provided 'as-is', without any express or implied warranty.
> In no event will the authors be held liable for any damages arising from the
> use of this software.
>
> Permission is granted to anyone to use this software for any purpose,
> including commercial applications, and to alter it and redistribute it
> freely, subject to the following restrictions:
>
> 1. The origin of this software must not be misrepresented; you must not claim
>    that you wrote the original software. If you use this software in a
>    product, an acknowledgment in the product documentation would be
>    appreciated but is not required.
> 2. Altered source versions must be plainly marked as such, and must not be
>    misrepresented as being the original software.
> 3. This notice may not be removed or altered from any source distribution.
