#ifndef __VSDK_DOOM_MAP_SONG__
#define __VSDK_DOOM_MAP_SONG__

#include "java/lang/String.h"

/**
The song of each map of the games of the Doom engine (S_Start): the one with the
name of the map in the episodes 1 to 3 of Doom, some of them again in the
episode 4, and a list of their own for the maps of Doom II.

C++ port of Java's `vsdk.toolkit.media.doom.DoomMapSong`.
C++ port notes: the names are matched by hand, not with `java::util::regex`,
which the minimalistic kernel does not have; `lumpOf` gives an empty string
where Java gives null.
*/
class DoomMapSong
{
  private:
    DoomMapSong();

    static bool isDigit(char c, char first, char last);

  public:
    /**
    The lump of the song of a map (D_E1M1 for E1M1, D_RUNNIN for MAP01), or an empty string
    for a name that is not of a map of the games
    */
    static java::String lumpOf(const java::String &mapName);
};

#endif
