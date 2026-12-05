#ifndef __RANDOM_ACCESS_FILE__
#define __RANDOM_ACCESS_FILE__

#include <cstdio>

#include "java/io/FileDescriptor.h"
#include "java/io/_FileDescriptorImpl.h"
#include "java/lang/String.h"
#include "java/nio/channels/FileChannel.h"
#include "java/nio/channels/_FileChannelImpl.h"

namespace java {

/**
C++ port of `java.io.RandomAccessFile`: a file read and written at any byte
position. Mode `"r"` opens for reading, mode `"rw"` for reading and writing;
as in Java, `"rw"` creates the file when it does not exist and does not
truncate it (use `setLength(0)` for that). Failed operations throw
`IOException`, as in Java; an unknown mode throws `IllegalArgumentException`.
Deviation from Java: the constructor does not throw `FileNotFoundException`;
`getFD().valid()` tells whether the file could be opened, and a file that is
not open behaves as a closed one. The `DataInput`/`DataOutput` methods are
not ported: `vsdk/toolkit/io/FilePersistenceElement` reads and writes the values
through the streams of the file.
*/
class RandomAccessFile {
  private:
    FILE *stream;
    bool writable;
    // C streams need a positioning call between a read and a write
    int lastOperation;
    _FileDescriptorImpl fd;
    _FileChannelImpl channel;

    FILE *
    openStream();

    void
    switchTo(int operation);

  public:
    RandomAccessFile(const String &name, const String &mode);
    virtual ~RandomAccessFile();

    FileDescriptor &
    getFD();

    FileChannel *
    getChannel();

    int
    read();

    int
    read(unsigned char *buffer, int offset, int length);

    int
    skipBytes(int count);

    void
    write(int value);

    void
    write(const unsigned char *buffer, int offset, int length);

    long
    getFilePointer();

    void
    seek(long newPosition);

    long
    length();

    void
    setLength(long newLength);

    void
    close();
};

}

#endif
