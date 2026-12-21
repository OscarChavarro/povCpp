#ifndef __VSDK_WAD_DIRECTORY__
#define __VSDK_WAD_DIRECTORY__

#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/geometry/doom/wad/WadLump.h"

/**
The directory of a WAD file, the archive of the games of the Doom engine: its
type and its lumps, in the order of the file.
*/
class WadDirectory
{
  private:
    // "IWAD" (the data of a game) or "PWAD" (a patch over it)
    java::String identification;
    java::ArrayList<WadLump> lumps;

  public:
    WadDirectory();
    WadDirectory(const java::String &inIdentification, const java::ArrayList<WadLump> &inLumps);

    const java::String &getIdentification() const;
    int getLumpCount() const;
    const WadLump &getLump(int index) const;

    /**
    The index of the last lump with the name, case ignored, as the games
    look for a lump: a later lump replaces an earlier one. -1 if none.
    */
    int findLump(const java::String &name) const;
};

inline WadDirectory::WadDirectory()
    : identification(), lumps()
{
}

inline WadDirectory::WadDirectory(const java::String &inIdentification, const java::ArrayList<WadLump> &inLumps)
    : identification(inIdentification), lumps(inLumps)
{
}

inline const java::String &WadDirectory::getIdentification() const
{
    return identification;
}

inline int WadDirectory::getLumpCount() const
{
    return static_cast<int>(lumps.size());
}

inline const WadLump &WadDirectory::getLump(int index) const
{
    return lumps.get(index);
}

#endif
