#include <cerrno>
#include <cstdio>
#include <cstring>

#include "java/io/ByteArrayOutputStream.h"
#include "java/io/File.h"
#include "java/io/FileInputStream.h"
#include "java/io/FileOutputStream.h"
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

unsigned char *
Files::readAllBytes(const Path &path, int *length)
{
    const String name = systemName(path);
    FileInputStream input(name.c_str());
    if ( !input.getFD().valid() ) {
        throw IOException(name + ": " + std::strerror(errno));
    }
    ByteArrayOutputStream content;
    unsigned char buffer[4096];
    int count;
    while ( (count = input.read(buffer, 0, static_cast<int>(sizeof(buffer)))) > 0 ) {
        content.write(buffer, 0, count);
    }
    input.close();
    *length = content.size();
    unsigned char *bytes = new unsigned char[static_cast<size_t>(content.size())];
    if ( content.size() > 0 ) {
        std::memcpy(bytes, content.toByteArray(), static_cast<size_t>(content.size()));
    }
    return bytes;
}

Path
Files::write(const Path &path, const unsigned char *bytes, int length)
{
    const String name = systemName(path);
    FileOutputStream output(name.c_str());
    if ( !output.getFD().valid() ) {
        throw IOException(name + ": " + std::strerror(errno));
    }
    output.write(bytes, 0, length);
    output.close();
    return path;
}

Path
Files::copy(const Path &source, const Path &target)
{
    const String sourceName = systemName(source);
    const String targetName = systemName(target);
    FileInputStream input(sourceName.c_str());
    if ( !input.getFD().valid() ) {
        throw IOException(sourceName + ": " + std::strerror(errno));
    }
    if ( sourceName.equals(targetName) ) {
        // As in Java, a file copied over itself does not change
        return target;
    }
    if ( File(sourceName).isDirectory() ) {
        throw IOException(sourceName + ": Is a directory");
    }
    if ( File(targetName).exists() ) {
        // Java's FileAlreadyExistsException
        throw IOException(targetName);
    }
    FileOutputStream output(targetName.c_str());
    if ( !output.getFD().valid() ) {
        throw IOException(targetName + ": " + std::strerror(errno));
    }
    try {
        unsigned char buffer[4096];
        int count;
        while ( (count = input.read(buffer, 0, static_cast<int>(sizeof(buffer)))) > 0 ) {
            output.write(buffer, 0, count);
        }
        output.close();
    }
    catch ( const IOException & ) {
        output.dispose();
        std::remove(targetName.c_str());
        throw;
    }
    return target;
}

Path
Files::copy(const Path &source, const Path &target, StandardCopyOption option)
{
    const String sourceName = systemName(source);
    const File sourceFile(sourceName);
    if ( option == StandardCopyOption::REPLACE_EXISTING && sourceFile.isFile() && sourceFile.canRead() &&
         !sourceName.equals(systemName(target)) ) {
        deleteIfExists(target);
    }
    return copy(source, target);
}

bool
Files::deleteIfExists(const Path &path)
{
    const String name = systemName(path);
    if ( std::remove(name.c_str()) == 0 ) {
        return true;
    }
    const int error = errno;
    if ( error == ENOENT ) {
        return false;
    }
    throw IOException(name + ": " + std::strerror(error));
}

String
Files::systemName(const Path &path)
{
    return path.toString().isEmpty() ? String(".") : path.toString();
}

}
