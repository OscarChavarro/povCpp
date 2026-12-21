#ifndef __WINDOW_EVENT_SOURCE__
#define __WINDOW_EVENT_SOURCE__

class VideoWindow;

/**
A source of events besides the window, as the joysticks: the window reads it
each time it reads the events of the system (SDL_PumpEventsInternal).
*/
class WindowEventSource
{
  public:
    virtual ~WindowEventSource();

    /**
    The window that reads it, or nullptr when the window stops reading it or goes away
    (VideoWindow::setEventSource).
    */
    virtual void setVideo(VideoWindow *video) = 0;

    /**
    Gives its new events to the window (VideoWindow::pushEvent).
    */
    virtual void pump(VideoWindow &video) = 0;

    /**
    True when it has to be read now and then, so the window must not sleep until the system has an event
    (SDL_events_need_polling: a joystick is open).
    */
    virtual bool needsPolling() const = 0;

    /**
    True when it has to be read every few seconds even while the window waits for the system
    (SDL_events_need_periodic_poll: the joysticks are on).
    */
    virtual bool needsPeriodicPoll() const = 0;
};

inline WindowEventSource::~WindowEventSource()
{
}

#endif
