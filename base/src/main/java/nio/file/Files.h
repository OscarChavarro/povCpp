#ifndef __JAVA_FILES__
#define __JAVA_FILES__

#include "java/lang/String.h"
#include "java/nio/file/Path.h"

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
    Deletes a file, a symbolic link (not its target) or an empty directory.
    C++ has no `Files.delete` nor `File.delete`: `delete` is a reserved word.
    @return false if the file did not exist
    @throws IOException if the file could not be deleted
    */
    static bool deleteIfExists(const Path &path);

  private:
    Files();
};

}

#endif
