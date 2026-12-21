#ifndef __WINDOW_EVENT_QUEUE__
#define __WINDOW_EVENT_QUEUE__

#include "vsdk/toolkit/gui/window/WindowEvent.h"

/**
The queue of the events of a window, as the one of SDL_events.c of SDL 2.0.20:
at most MAX_EVENTS events, and the sentinel events that end each cycle of
SDL_PollEvent.
*/
class WindowEventQueue
{
  public:
    static constexpr int MAX_EVENTS = 65535;

    // SDL_POLLSENTINEL
    static constexpr int SENTINEL = 0x7F00;

  private:
    // The events, in a ring that grows when it is full
    WindowEvent *events;
    int capacity;
    int head;
    int count;
    int sentinelsPending;

    WindowEvent &at(int i);
    void removeAt(int i);

  public:
    WindowEventQueue();
    ~WindowEventQueue();
    WindowEventQueue(const WindowEventQueue &) = delete;
    WindowEventQueue &operator=(const WindowEventQueue &) = delete;

    bool add(const WindowEvent &event);

    int peep(WindowEvent *event, bool get, bool includeSentinel);

    void flush(int type);

    void removeWindowEvents(int windowEvent, bool alsoResized);

    void updateForDeviceRemoval(int type, int deviceIndex);

    int getSentinelsPending() const;
};

inline WindowEvent &WindowEventQueue::at(int i)
{
    return events[(head + i) % capacity];
}

inline int WindowEventQueue::getSentinelsPending() const
{
    return sentinelsPending;
}

#endif
