#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/media/doom/DoomSpriteFrames.h"

int DoomSpriteFrames::find(const java::String &name) const
{
    for (int i = 0; i < getCount(); i++)
    {
        if (names.get(i).equalsIgnoreCase(name))
        {
            return i;
        }
    }
    return -1;
}
