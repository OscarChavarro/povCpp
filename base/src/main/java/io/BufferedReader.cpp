#include <cstring>

#include "java/lang/StringBuilder.h"

#include "java/io/BufferedReader.h"

namespace java {

BufferedReader::BufferedReader(Reader *in) :
    in(in), position(0), count(0), skipLF(false)
{
}

/**
Leaves at least one character in the buffer, without the "\n" of a "\r\n"
whose "\r" ended the last line.
@return false at the end of the stream
*/
bool
BufferedReader::fill()
{
    for ( ;; ) {
        if ( position >= count ) {
            count = in->read(buffer, 0, static_cast<int>(sizeof(buffer)));
            position = 0;
            if ( count <= 0 ) {
                count = 0;
                return false;
            }
        }
        if ( !skipLF ) {
            return true;
        }
        skipLF = false;
        if ( buffer[position] != '\n' ) {
            return true;
        }
        position++;
    }
}

int
BufferedReader::read()
{
    return fill() ? static_cast<unsigned char>(buffer[position++]) : -1;
}

int
BufferedReader::read(char *outBuffer, int offset, int length)
{
    if ( length == 0 ) {
        return 0;
    }
    if ( !fill() ) {
        return -1;
    }
    const int available = count - position;
    const int copied = length < available ? length : available;
    std::memcpy(outBuffer + offset, buffer + position, static_cast<std::size_t>(copied));
    position += copied;
    return copied;
}

bool
BufferedReader::readLine(java::String &outLine)
{
    java::StringBuilder line;
    int c = read();

    if ( c < 0 ) {
        return false;
    }
    while ( c >= 0 && c != '\n' && c != '\r' ) {
        line.append(static_cast<char>(c));
        c = read();
    }
    // As Java, the "\n" of a "\r\n" is skipped in the next read, so this
    // one does not block waiting for it
    skipLF = c == '\r';
    outLine = line.toString();
    return true;
}

void
BufferedReader::close()
{
    in->close();
}

}
