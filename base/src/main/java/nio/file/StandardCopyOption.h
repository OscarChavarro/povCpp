#ifndef __JAVA_STANDARD_COPY_OPTION__
#define __JAVA_STANDARD_COPY_OPTION__

namespace java {

/**
C++ port of the part of `java.nio.file.StandardCopyOption` used by VITRAL.
*/
enum class StandardCopyOption {
    /// Replaces the target file if it exists
    REPLACE_EXISTING
};

}

#endif
