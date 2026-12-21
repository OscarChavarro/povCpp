#ifndef __VSDK_DOOM_SPRITE_FRAMES_PERSISTENCE__
#define __VSDK_DOOM_SPRITE_FRAMES_PERSISTENCE__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/io/geometry/doom/wad/WadDirectory.h"
#include "vsdk/toolkit/media/doom/DoomSpriteFrames.h"

class PersistenceElement;

/**
Reads, from the element that holds a whole WAD file, the frames of some sprites (DoomSpriteFrames): the pictures
between S_START and S_END (or SS_START and SS_END) whose names start with the name of one of the sprites. As in the
engine, the last lump of a name counts. A lump that can not be read throws java::IOException.
*/
class DoomSpriteFramesPersistence
{
  public:
    /**
    The frames of the sprites of the names (4 letters each: PISG), owned by the caller
    */
    static DoomSpriteFrames *importSpriteFrames(PersistenceElement &wad, const WadDirectory &directory,
                                                const java::ArrayList<java::String> &sprites);
};

#endif
