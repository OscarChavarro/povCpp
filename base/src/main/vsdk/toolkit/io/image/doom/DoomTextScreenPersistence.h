#ifndef __VSDK_DOOM_TEXT_SCREEN_PERSISTENCE__
#define __VSDK_DOOM_TEXT_SCREEN_PERSISTENCE__

#include "vsdk/toolkit/media/doom/DoomTextScreen.h"

class PersistenceElement;

/**
Reads the screens of the text mode of the Doom engine (ENDOOM, ENDTEXT, ENDSTRF): the character and the attribute of
each cell, row by row, as the memory of the text mode of the PC keeps them
*/
class DoomTextScreenPersistence
{
  public:
    /// The bytes of a screen: two for each cell
    static constexpr int SIZE = 2 * DoomTextScreen::WIDTH * DoomTextScreen::HEIGHT;

    /**
    The screen of the lump, owned by the caller; the bytes after SIZE are not read into it. Throws
    java::IOException when the lump can not be read or is shorter than SIZE.
    */
    static DoomTextScreen *importTextScreen(PersistenceElement &in, int length);
};

#endif
