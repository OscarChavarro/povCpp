#include "vsdk/toolkit/gui/window/WindowEventQueue.h"

WindowEventQueue::WindowEventQueue()
    : events(new WindowEvent[64]), capacity(64), head(0), count(0), sentinelsPending(0)
{
}

WindowEventQueue::~WindowEventQueue()
{
    delete[] events;
}

/**
Adds the event at the end (SDL_AddEvent), and false when the queue is full.
*/
bool WindowEventQueue::add(const WindowEvent &event)
{
    if (count >= MAX_EVENTS)
    {
        return false;
    }
    if (count == capacity)
    {
        WindowEvent *bigger = new WindowEvent[capacity * 2];
        for (int i = 0; i < count; i++)
        {
            bigger[i] = at(i);
        }
        delete[] events;
        events = bigger;
        capacity *= 2;
        head = 0;
    }
    events[(head + count) % capacity] = event;
    count++;
    if (event.getType() == SENTINEL)
    {
        sentinelsPending++;
    }
    return true;
}

void WindowEventQueue::removeAt(int i)
{
    if (at(i).getType() == SENTINEL)
    {
        sentinelsPending--;
    }
    if (i == 0)
    {
        head = (head + 1) % capacity;
    }
    else
    {
        for (int j = i; j < count - 1; j++)
        {
            at(j) = at(j + 1);
        }
    }
    count--;
}

/**
SDL_PeepEventsInternal for one event of any type: with an event, takes (get) or
copies the first one, and gives 1, or 0 when there is none; without, gives how
many there are.  A sentinel only counts with includeSentinel, when it is the
last one pending, and is skipped otherwise.
*/
int WindowEventQueue::peep(WindowEvent *event, bool get, bool includeSentinel)
{
    int used = 0;
    int i = 0;

    while (i < count && (event == nullptr || used < 1))
    {
        const int type = at(i).getType();
        bool removed = false;

        if (event != nullptr)
        {
            *event = at(i);
            if (get)
            {
                removeAt(i);
                removed = true;
            }
        }
        if (!removed)
        {
            i++;
        }
        if (type == SENTINEL && (!includeSentinel || sentinelsPending > 0))
        {
            continue;
        }
        used++;
    }
    return used;
}

/**
Removes the events of the type (SDL_FlushEvent).
*/
void WindowEventQueue::flush(int type)
{
    int i = 0;

    while (i < count)
    {
        if (at(i).getType() == type)
        {
            removeAt(i);
        }
        else
        {
            i++;
        }
    }
}

/**
Removes the pending events of the window of the kind, and the resizes too
when alsoResized (the filters of SDL_SendWindowEvent).
*/
void WindowEventQueue::removeWindowEvents(int windowEvent, bool alsoResized)
{
    int i = 0;

    while (i < count)
    {
        const WindowEvent &event = at(i);
        if (event.getType() == WindowEvent::WINDOW &&
            (event.getWindowEvent() == windowEvent ||
             (alsoResized && event.getWindowEvent() == WindowEvent::WINDOW_RESIZED)))
        {
            removeAt(i);
        }
        else
        {
            i++;
        }
    }
}

/**
UpdateEventsForDeviceRemoval of the joysticks and of the game controllers of SDL: the pending added
events of the type are taken out, the one of the removed device is dropped, the later devices go one
index down, and the events go back at the end of the queue.
*/
void WindowEventQueue::updateForDeviceRemoval(int type, int deviceIndex)
{
    int found = 0;

    for (int i = 0; i < count; i++)
    {
        if (at(i).getType() == type)
        {
            found++;
        }
    }
    if (found == 0)
    {
        return;
    }

    int *devices = new int[found];
    int taken = 0;
    int i = 0;

    while (i < count)
    {
        if (at(i).getType() == type)
        {
            devices[taken++] = at(i).getWhich();
            removeAt(i);
        }
        else
        {
            i++;
        }
    }
    for (int j = 0; j < taken; j++)
    {
        if (devices[j] < deviceIndex)
        {
            // No change for index values lower than the removed device
            add(WindowEvent::joystickDevice(type, devices[j]));
        }
        else if (devices[j] > deviceIndex)
        {
            // Fix up the device index if greater than the removed device
            add(WindowEvent::joystickDevice(type, devices[j] - 1));
        }
    }
    delete[] devices;
}
