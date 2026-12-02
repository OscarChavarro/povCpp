#ifndef __TEST_TEMPORARY_FILE__
#define __TEST_TEMPORARY_FILE__

#include <cstdio>
#include <cstdlib>
#include <cstring>

#include <unistd.h>

// Test support: a new empty file in $TMPDIR (or /tmp), removed when the
// object goes out of scope.
class TemporaryFile {
  private:
    char path[512];

  public:
    TemporaryFile() {
        const char *dir = std::getenv("TMPDIR");
        if ( dir == nullptr || dir[0] == '\0' ) {
            dir = "/tmp";
        }
        std::snprintf(path, sizeof(path), "%s/vitralTestXXXXXX", dir);
        const int fd = mkstemp(path);
        if ( fd >= 0 ) {
            close(fd);
        }
        else {
            path[0] = '\0';
        }
    }

    ~TemporaryFile() {
        if ( path[0] != '\0' ) {
            std::remove(path);
        }
    }

    const char *name() const { return path; }

    // Replaces the content of the file
    void write(const unsigned char *bytes, int length) const {
        FILE *f = std::fopen(path, "wb");
        if ( f != nullptr ) {
            std::fwrite(bytes, 1, static_cast<size_t>(length), f);
            std::fclose(f);
        }
    }
};

#endif
