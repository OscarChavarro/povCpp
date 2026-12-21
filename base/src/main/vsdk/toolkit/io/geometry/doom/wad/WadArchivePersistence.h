#ifndef __VSDK_WAD_ARCHIVE_PERSISTENCE__
#define __VSDK_WAD_ARCHIVE_PERSISTENCE__

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/geometry/doom/wad/WadDirectory.h"
#include "vsdk/toolkit/io/geometry/doom/wad/WadHeader.h"

class PersistenceElement;

/**
Reads and writes the header and the directory of a WAD file, and reads the
bytes of its lumps.

The element holds the whole file and is seekable: the positions of the file
count from its first byte. The reader labels the header and every entry, so
that a MonitoredPersistenceElement can describe the bytes. A read or a write
that fails throws java::IOException.
*/
class WadArchivePersistence
{
  private:
    // Type names of the labels, as the classes are named in VITRAL
    static constexpr const char *DIRECTORY_TYPE = "vsdk.toolkit.common.archive.WadDirectory";
    static constexpr const char *LUMP_TYPE = "vsdk.toolkit.common.archive.WadLump";

    static void check(int status, const char *what);

    static int readInt(PersistenceElement &in);

    /**
    The text and null characters up to its size
    */
    static void writeText(PersistenceElement &out, const java::String &text, int size);

  public:
    // Sizes, in bytes: the header (identification, lump count, position of the
    // directory), an entry of the directory (position, size, name) and a name
    static constexpr int HEADER_SIZE = 12;
    static constexpr int ENTRY_SIZE = 16;
    static constexpr int NAME_SIZE = 8;
    static constexpr int IDENTIFICATION_SIZE = 4;

    /**
    The header and then the directory, wherever the header says it is
    */
    static WadDirectory importDirectory(PersistenceElement &in);
    /**
    The header, at the start of the file
    */
    static WadHeader importHeader(PersistenceElement &in);
    /**
    The entries of the directory of the header, at the position of the element
    */
    static WadDirectory importEntries(PersistenceElement &in, const WadHeader &header);
    static java::ArrayList<unsigned char> importLump(PersistenceElement &in, const WadLump &lump);

    /**
    The header, at the position of the element, with the position of the
    directory in the file
    */
    static void exportHeader(PersistenceElement &out, const WadDirectory &directory, int directoryPosition);
    /**
    The entries of the directory, at the position of the element
    */
    static void exportDirectory(PersistenceElement &out, const WadDirectory &directory);
};

#endif
