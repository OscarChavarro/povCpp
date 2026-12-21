#ifndef __VSDK_DOOM_SPRITE_FRAMES__
#define __VSDK_DOOM_SPRITE_FRAMES__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/media/doom/DoomPicture.h"

/**
Pictures of the frames of sprites of a WAD, each one with the name of its lump (the sprite, the frame as a letter
and the rotation: PISGA0), and with its offsets, which place it on the screen or on its thing
*/
class DoomSpriteFrames
{
  private:
    java::ArrayList<java::String> names;
    java::ArrayList<DoomPicture> pictures;

  public:
    DoomSpriteFrames(const java::ArrayList<java::String> &inNames, const java::ArrayList<DoomPicture> &inPictures);

    int getCount() const;
    const java::String &getName(int frame) const;
    const DoomPicture &getPicture(int frame) const;
    /**
    The frame of a lump name, without case, or -1
    */
    int find(const java::String &name) const;
};

inline DoomSpriteFrames::DoomSpriteFrames(const java::ArrayList<java::String> &inNames,
                                          const java::ArrayList<DoomPicture> &inPictures)
    : names(inNames), pictures(inPictures)
{
}

inline int DoomSpriteFrames::getCount() const
{
    return static_cast<int>(names.size());
}

inline const java::String &DoomSpriteFrames::getName(int frame) const
{
    return names.get(frame);
}

inline const DoomPicture &DoomSpriteFrames::getPicture(int frame) const
{
    return pictures.get(frame);
}

#endif
