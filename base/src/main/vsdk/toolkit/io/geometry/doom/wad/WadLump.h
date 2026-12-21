#ifndef __VSDK_WAD_LUMP__
#define __VSDK_WAD_LUMP__

#include "java/lang/String.h"

/**
An entry of the directory of a WAD file: the name of a lump and where its
bytes are in the file.
*/
class WadLump
{
  private:
    // Up to 8 characters, without the null characters of the file
    java::String name;
    // Bytes from the start of the file
    int position;
    int size;

  public:
    // Only used by ArrayList
    WadLump();
    WadLump(const java::String &inName, int inPosition, int inSize);

    const java::String &getName() const;
    int getPosition() const;
    int getSize() const;
};

inline WadLump::WadLump()
    : name(), position(0), size(0)
{
}

inline WadLump::WadLump(const java::String &inName, int inPosition, int inSize)
    : name(inName), position(inPosition), size(inSize)
{
}

inline const java::String &WadLump::getName() const
{
    return name;
}

inline int WadLump::getPosition() const
{
    return position;
}

inline int WadLump::getSize() const
{
    return size;
}

#endif
