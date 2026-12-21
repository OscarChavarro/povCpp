#ifndef __VSDK_WAD_HEADER__
#define __VSDK_WAD_HEADER__

#include "java/lang/String.h"

/**
The header of a WAD file: its type, how many lumps its directory has and
where the directory is in the file.
*/
class WadHeader
{
  private:
    // "IWAD" (the data of a game) or "PWAD" (a patch over it)
    java::String identification;
    int lumpCount;
    // Bytes from the start of the file
    int directoryPosition;

  public:
    WadHeader();
    WadHeader(const java::String &inIdentification, int inLumpCount, int inDirectoryPosition);

    const java::String &getIdentification() const;
    int getLumpCount() const;
    int getDirectoryPosition() const;
};

inline WadHeader::WadHeader()
    : identification(), lumpCount(0), directoryPosition(0)
{
}

inline WadHeader::WadHeader(const java::String &inIdentification, int inLumpCount, int inDirectoryPosition)
    : identification(inIdentification), lumpCount(inLumpCount), directoryPosition(inDirectoryPosition)
{
}

inline const java::String &WadHeader::getIdentification() const
{
    return identification;
}

inline int WadHeader::getLumpCount() const
{
    return lumpCount;
}

inline int WadHeader::getDirectoryPosition() const
{
    return directoryPosition;
}

#endif
