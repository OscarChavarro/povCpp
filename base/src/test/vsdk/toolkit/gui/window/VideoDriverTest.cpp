#include <gtest/gtest.h>

#include "vsdk/toolkit/gui/window/DummyVideoDriver.h"

namespace
{
VideoDriver *nativeDriver = nullptr;

VideoDriver *createNative()
{
    nativeDriver = new DummyVideoDriver();
    return nativeDriver;
}

VideoDriver *createNone()
{
    return nullptr;
}

// Whether the list of names gives the native driver, the dummy one or none
char chosen(const char *names)
{
    nativeDriver = nullptr;
    VideoDriver *driver = VideoDriver::create(names, "x11", createNative);
    const char kind = driver == nullptr ? '-' : (driver == nativeDriver ? 'n' : 'd');
    delete driver;
    return kind;
}
}

TEST(VideoDriverTest, given_aListOfNames_when_creating_then_itGivesTheFirstDriverThatWorks)
{
    EXPECT_EQ('n', chosen(""));
    EXPECT_EQ('n', chosen("x11"));
    EXPECT_EQ('n', chosen("wayland,X11"));
    EXPECT_EQ('d', chosen("dummy"));
    EXPECT_EQ('-', chosen("wayland"));
    EXPECT_EQ('-', chosen("wayland,dummy"));
    EXPECT_EQ(nullptr, VideoDriver::create("", "x11", createNone));
}
