#ifndef __VSDK_DOOM_TEST_WADS__
#define __VSDK_DOOM_TEST_WADS__

#include "java/lang/String.h"

/**
The WAD files that the tests read, in the folder etc/wad of the repository, where the user copies them: VITRAL does
not distribute any. They are doom.wad, the IWAD of The Ultimate Doom, and doomShareware.wad, freedoom1.wad of
Freedoom (https://freedoom.github.io/) renamed. A test that does not find its WAD file is skipped, with a message
that says where to copy it.
*/
class DoomTestWads
{
  public:
    static java::String folder();
    static java::String pathOf(const char *fileName);
    static java::String notFound(const char *fileName);
};

/**
The folder of the WAD files of the tests, etc/wad of the repository
*/
inline java::String DoomTestWads::folder()
{
    return java::String(VITRAL_REPOSITORY_ROOT) + "/etc/wad";
}

/**
The path of a WAD file of the tests
*/
inline java::String DoomTestWads::pathOf(const char *fileName)
{
    return folder() + "/" + fileName;
}

/**
The message of a test skipped because its WAD file is not there
*/
inline java::String DoomTestWads::notFound(const char *fileName)
{
    return pathOf(fileName) + " not found: copy your WAD files (doom.wad of The Ultimate Doom; doomShareware.wad, " +
           "which is freedoom1.wad of Freedoom) to the folder " + folder() + " to run this test";
}

#endif
