#include <gtest/gtest.h>

#include "vsdk/toolkit/gui/KeyEvent.h"
#include "vsdk/toolkit/gui/window/DummyVideoDriver.h"
#include "vsdk/toolkit/gui/window/VideoWindow.h"

namespace
{
/**
The next event of the type that is waiting, or an empty one. The poll that finds no event ends a cycle, and the
events that were added after the last poll come in the next one
*/
WindowEvent next(VideoWindow &video, int type)
{
    for (int cycle = 0; cycle < 2; cycle++)
    {
        WindowEvent event;
        while (video.pollEvent(&event))
        {
            if (event.getType() == type)
            {
                return event;
            }
        }
    }
    return WindowEvent();
}
}

TEST(VideoWindowTest, given_noDriver_when_creating_then_theWindowIsNotReady)
{
    VideoWindow video(nullptr);
    EXPECT_FALSE(video.isReady());
    EXPECT_FALSE(video.createWindow("", 0, 0, 10, 10, 0));
}

TEST(VideoWindowTest, given_theDummyDriver_when_creatingACenteredWindow_then_itIsInTheMiddleOfTheDisplay)
{
    VideoWindow video(new DummyVideoDriver());
    ASSERT_TRUE(video.isReady());
    ASSERT_EQ(1, video.getDisplayCount());
    ASSERT_TRUE(video.createWindow("window", VideoWindow::POSITION_CENTERED, VideoWindow::POSITION_CENTERED, 320, 200,
                                   VideoWindow::WINDOW_RESIZABLE));
    EXPECT_EQ((1024 - 320) / 2, video.getX());
    EXPECT_EQ((768 - 200) / 2, video.getY());
    EXPECT_NE(0, video.getWindowFlags() & VideoWindow::WINDOW_SHOWN);

    video.setWindowMinimumSize(400, 300);
    int width, height;
    video.getWindowSize(width, height);
    EXPECT_EQ(400, width);
    EXPECT_EQ(300, height);
}

TEST(VideoWindowTest, given_theShiftKeyDown_when_aLetterGoesDown_then_theEventHasItsKeyItsCharacterAndTheMask)
{
    VideoWindow video(new DummyVideoDriver());
    ASSERT_TRUE(video.createWindow("window", 0, 0, 320, 200, 0));
    video.sendKeyboardKey(true, KeyEvent::KEY_LSHIFT);
    EXPECT_EQ(+KeyEvent::KEY_LSHIFT, next(video, WindowEvent::KEY_DOWN).getKeyEvent().keycode);
    video.sendKeyboardKey(true, KeyEvent::KEY_a);
    const KeyEvent key = next(video, WindowEvent::KEY_DOWN).getKeyEvent();
    EXPECT_EQ(+KeyEvent::KEY_a, key.keycode);
    EXPECT_EQ('a', key.unicodeId);
    EXPECT_EQ(KeyEvent::MASK_SHIFT | KeyEvent::MASK_LSHIFT, key.modifierMask);
    EXPECT_TRUE(video.isKeyPressed(KeyEvent::KEY_a));
    video.sendKeyboardKey(false, KeyEvent::KEY_a);
    EXPECT_EQ(+KeyEvent::KEY_a, next(video, WindowEvent::KEY_UP).getKeyEvent().keycode);
    EXPECT_FALSE(video.isKeyPressed(KeyEvent::KEY_a));
}

TEST(VideoWindowTest, given_theMouseInTheWindow_when_itMovesAndClicks_then_theEventsHaveItsPlaceAndItsButtons)
{
    VideoWindow video(new DummyVideoDriver());
    ASSERT_TRUE(video.createWindow("window", 0, 0, 320, 200, 0));
    video.setMouseFocus(true);
    video.sendMouseMotion(false, 10, 20);
    video.sendMouseMotion(false, 15, 18);
    EXPECT_EQ(10, next(video, WindowEvent::MOUSE_MOTION).getX());
    const WindowEvent motion = next(video, WindowEvent::MOUSE_MOTION);
    EXPECT_EQ(5, motion.getXrel());
    EXPECT_EQ(-2, motion.getYrel());
    video.sendMouseButton(true, WindowEvent::BUTTON_RIGHT);
    EXPECT_EQ(+WindowEvent::BUTTON_RIGHT, next(video, WindowEvent::MOUSE_BUTTON_DOWN).getButton());
    video.sendMouseWheel(0.0f, 0.5f);
    video.sendMouseWheel(0.0f, 0.5f);
    // Half a step is kept for the next one
    EXPECT_EQ(0, next(video, WindowEvent::MOUSE_WHEEL).getWheelY());
    EXPECT_EQ(1, next(video, WindowEvent::MOUSE_WHEEL).getWheelY());
}
