#ifndef __JAVA_BYTE_BUFFER__
#define __JAVA_BYTE_BUFFER__

#include "java/nio/Buffer.h"

namespace java {

/**
Emulation of `java.nio.ByteBuffer`, the part that a channel needs: a buffer
over an array of bytes of the caller, which is not copied nor owned.

Deviations from Java: the bytes are `unsigned char`, as in the rest of the
port, and an array has no length of its own, so it is a parameter and only
negative offsets and lengths are rejected.
*/
class ByteBuffer final : public Buffer {
  private:
    unsigned char *const bytes;

    ByteBuffer(unsigned char *array, int length) : Buffer(length), bytes(array) {}

  public:
    /**
    A buffer over the whole array.
    @throws IndexOutOfBoundsException when the length is negative
    */
    static ByteBuffer wrap(unsigned char *array, int length);

    /// @return the array of the buffer
    unsigned char *array() const { return bytes; }

    /**
    Copies the next `length` bytes to `destination`, from its index `offset`.
    @throws IndexOutOfBoundsException when the offset or the length are negative
    @throws BufferUnderflowException when fewer bytes remain
    */
    ByteBuffer &get(unsigned char *destination, int offset, int length);
};

}

#endif
