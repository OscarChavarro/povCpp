#include <gtest/gtest.h>

#include "vsdk/toolkit/gui/window/WindowEvent.h"
#include "vsdk/toolkit/gui/window/WindowEventQueue.h"

/**
When a device goes away, its pending event is dropped and the later devices move down one index, at the end of
the queue, as SDL_PrivateJoystickRemoved does with SDL_JOYDEVICEADDED
*/
TEST(WindowEventQueueTest, given_addedDevices_when_oneGoesAway_then_theLaterOnesAreRenumberedAtTheEnd)
{
    // Copies, since EXPECT_EQ takes its values by reference (no definition of the constants in C++11)
    const int added = WindowEvent::JOY_DEVICE_ADDED;
    const int controllerAdded = WindowEvent::CONTROLLER_DEVICE_ADDED;
    const int wheel = WindowEvent::MOUSE_WHEEL;
    WindowEventQueue queue;
    WindowEvent event;

    queue.add(WindowEvent::joystickDevice(WindowEvent::JOY_DEVICE_ADDED, 0));
    queue.add(WindowEvent::mouseWheel(1, 2));
    queue.add(WindowEvent::joystickDevice(WindowEvent::JOY_DEVICE_ADDED, 1));
    queue.add(WindowEvent::joystickDevice(WindowEvent::JOY_DEVICE_ADDED, 2));
    queue.add(WindowEvent::joystickDevice(WindowEvent::CONTROLLER_DEVICE_ADDED, 2));

    queue.updateForDeviceRemoval(WindowEvent::JOY_DEVICE_ADDED, 1);

    ASSERT_EQ(1, queue.peep(&event, true, false));
    EXPECT_EQ(wheel, event.getType());
    ASSERT_EQ(1, queue.peep(&event, true, false));
    EXPECT_EQ(controllerAdded, event.getType());
    EXPECT_EQ(2, event.getWhich());
    ASSERT_EQ(1, queue.peep(&event, true, false));
    EXPECT_EQ(added, event.getType());
    EXPECT_EQ(0, event.getWhich());
    ASSERT_EQ(1, queue.peep(&event, true, false));
    EXPECT_EQ(added, event.getType());
    EXPECT_EQ(1, event.getWhich());
    EXPECT_EQ(0, queue.peep(&event, true, false));
}
