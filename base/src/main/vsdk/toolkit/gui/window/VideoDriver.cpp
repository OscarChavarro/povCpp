#include "java/lang/String.h"
#include "vsdk/toolkit/gui/KeyEvent.h"
#include "vsdk/toolkit/gui/window/DummyVideoDriver.h"
#include "vsdk/toolkit/gui/window/VideoDriver.h"

VideoDriver *VideoDriver::create(const java::String &driverName, const char *nativeName,
                                 VideoDriver *(*createNative)())
{
    if (driverName.isEmpty())
    {
        return createNative();
    }
    if (driverName.equals("dummy"))
    {
        return new DummyVideoDriver();
    }

    int start = 0;
    while (start < driverName.length())
    {
        int end = driverName.indexOf(',', start);
        if (end < 0)
        {
            end = driverName.length();
        }
        if (driverName.substring(start, end).equalsIgnoreCase(nativeName))
        {
            VideoDriver *driver = createNative();
            if (driver != nullptr)
            {
                return driver;
            }
        }
        start = end + 1;
    }
    return nullptr;
}

unsigned int VideoDriver::getKeyCharacter(int key) const
{
    return static_cast<unsigned int>(KeyEvent::getKeyCharacter(key));
}
