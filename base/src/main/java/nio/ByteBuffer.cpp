#include <cstring>

#include "java/lang/IndexOutOfBoundsException.h"
#include "java/nio/BufferUnderflowException.h"
#include "java/nio/ByteBuffer.h"

namespace java {

ByteBuffer
ByteBuffer::wrap(unsigned char *array, int length)
{
    if ( length < 0 ) {
        throw IndexOutOfBoundsException();
    }
    return ByteBuffer(array, length);
}

ByteBuffer &
ByteBuffer::get(unsigned char *destination, int offset, int length)
{
    if ( offset < 0 || length < 0 ) {
        throw IndexOutOfBoundsException();
    }
    if ( length > remaining() ) {
        throw BufferUnderflowException();
    }
    if ( length > 0 ) {
        std::memcpy(destination + offset, bytes + position(), static_cast<size_t>(length));
        position(position() + length);
    }
    return *this;
}

}
