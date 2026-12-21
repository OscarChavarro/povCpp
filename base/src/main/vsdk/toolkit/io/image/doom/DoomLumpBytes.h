#ifndef __VSDK_DOOM_LUMP_BYTES__
#define __VSDK_DOOM_LUMP_BYTES__

#include "java/util/ArrayList.txx"

class PersistenceElement;

/**
The bytes of a lump of the Doom engine, read at once, with the little
endian numbers of its records. A read past the end throws
java::IOException, with the name of the reader.
*/
class DoomLumpBytes
{
  private:
    const char *reader;
    java::ArrayList<unsigned char> bytes;

  public:
    /**
    Reads length bytes of the element, inside a label of the type
    */
    DoomLumpBytes(PersistenceElement &in, int length, const char *inReader, const char *type, const char *name);

    int size() const;
    int readUnsignedByte(int position) const;
    int readShort(int position) const;
    int readInt(int position) const;
    /**
    A name of 8 characters at most, up to its first null character
    */
    java::String readName(int position) const;
    /**
    A text of length characters at most, up to its first null character
    */
    java::String readText(int position, int length) const;
    /**
    Throws java::IOException with the message
    */
    void fail(const char *message) const;
};

inline int DoomLumpBytes::size() const
{
    return static_cast<int>(bytes.size());
}

#endif
