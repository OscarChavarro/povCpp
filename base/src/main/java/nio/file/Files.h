#ifndef __JAVA_FILES__
#define __JAVA_FILES__

#include "java/lang/String.h"
#include "java/nio/file/Path.h"
#include "java/nio/file/StandardCopyOption.h"

namespace java {

/**
C++ port of the part of `java.nio.file.Files` used by VITRAL.
*/
class Files {
  public:
    /**
    Reads a whole text file.
    @throws IOException if the file could not be read
    */
    static String readString(const Path &path);

    /**
    Reads a whole file.
    @param length the number of bytes of the file (C++ has no
    `byte[].length`)
    @return the bytes, in an array owned by the caller (`delete[]`)
    @throws IOException if the file could not be read
    */
    static unsigned char *readAllBytes(const Path &path, int *length);

    /**
    Writes the bytes as the whole content of a file, which is created if it
    did not exist.
    @return `path`
    @throws IOException if the file could not be created or written
    */
    static Path write(const Path &path, const unsigned char *bytes, int length);

    /**
    Copies a file to another one, which must not exist.
    Deviation from Java: directories are not copied (Java creates an empty
    one), nor the permissions of the file.
    @return `target`
    @throws IOException if `target` exists or the file could not be copied
    */
    static Path copy(const Path &source, const Path &target);

    /**
    As the other `copy`, with the options of Java (one, as VITRAL has only
    `REPLACE_EXISTING`).
    */
    static Path copy(const Path &source, const Path &target, StandardCopyOption option);

    /**
    Deletes a file, a symbolic link (not its target) or an empty directory.
    C++ has no `Files.delete` nor `File.delete`: `delete` is a reserved word.
    @return false if the file did not exist
    @throws IOException if the file could not be deleted
    */
    static bool deleteIfExists(const Path &path);

  private:
    Files();

    // As in Java, the empty path is the current directory
    static String systemName(const Path &path);
};

}

#endif
