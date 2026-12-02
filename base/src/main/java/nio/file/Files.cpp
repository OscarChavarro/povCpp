#include <cerrno>
#include <cstdio>
#include <cstring>

#include "java/io/FileInputStream.h"
#include "java/io/IOException.h"
#include "java/lang/StringBuilder.h"
#include "java/nio/file/Files.h"

namespace java {

String
Files::readString(const Path &path)
{
    const String name = path.toString();
    FileInputStream input(name.c_str());
    if ( !input.getFD().valid() ) {
        throw IOException(name);
    }
    StringBuilder text;
    char buffer[4096];
    int count;
    while ( (count = input.read(reinterpret_cast<unsigned char *>(buffer), 0, static_cast<int>(sizeof(buffer)))) > 0 ) {
        text.append(buffer, 0, count);
    }
    input.close();
    return text.toString();
}

bool
Files::deleteIfExists(const Path &path)
{
    // As in Java, the empty path is the current directory
    const String name = path.toString().isEmpty() ? String(".") : path.toString();
    if ( std::remove(name.c_str()) == 0 ) {
        return true;
    }
    const int error = errno;
    if ( error == ENOENT ) {
        return false;
    }
    throw IOException(name + ": " + std::strerror(error));
}

}
