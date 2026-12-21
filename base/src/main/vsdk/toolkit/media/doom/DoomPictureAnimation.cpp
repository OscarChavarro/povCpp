#include "vsdk/toolkit/media/doom/DoomPictureAnimation.h"

DoomPictureAnimation::DoomPictureAnimation()
    : flat(false), names(), ticsPerFrame(1)
{
}

DoomPictureAnimation::DoomPictureAnimation(bool inFlat, const java::ArrayList<java::String> &inNames,
                                           int inTicsPerFrame)
    : flat(inFlat), names(inNames), ticsPerFrame(inTicsPerFrame)
{
}

int DoomPictureAnimation::indexOf(const java::String &name) const
{
    for (int i = 0; i < names.size(); i++)
    {
        if (names.get(i).equalsIgnoreCase(name))
        {
            return i;
        }
    }
    return -1;
}

java::String DoomPictureAnimation::getNameAt(const java::String &name, int tic) const
{
    const int index = indexOf(name);
    return index < 0 ? name : names.get((index + tic / ticsPerFrame) % names.size());
}
