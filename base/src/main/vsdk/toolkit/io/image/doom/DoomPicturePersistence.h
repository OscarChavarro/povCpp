#ifndef __VSDK_DOOM_PICTURE_PERSISTENCE__
#define __VSDK_DOOM_PICTURE_PERSISTENCE__

#include "vsdk/toolkit/media/doom/DoomPicture.h"

class PersistenceElement;

/**
Reads the images of the Doom engine:
- a picture (patches and sprites): width, height, left and top offsets (4
  shorts), the offset of each column in the lump (ints), and each column as
  posts: the row of the post (a byte, 255 ends the column), its length, a
  padding byte, its texels and another padding byte;
- a flat: rows of 64 texels, without transparent texels.
A lump that is not an image throws java::IOException.
*/
class DoomPicturePersistence
{
  public:
    static constexpr int FLAT_WIDTH = 64;
    // The largest width and height of a picture
    static constexpr int MAXIMUM_SIZE = 4096;

    static DoomPicture importPicture(PersistenceElement &in, int length);
    static DoomPicture importFlat(PersistenceElement &in, int length);
};

#endif
