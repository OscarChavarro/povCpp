#include <cstdio>
#include <cstdlib>
#include <string>

#include <stdlib.h>
#include <sys/stat.h>

#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/FileLocator.h"

// Files found by their name or in the folders of the search paths.

namespace {

// A new empty directory in $TMPDIR (or /tmp), removed with its content
class TemporaryDirectory {
  private:
    char path[512];

  public:
    TemporaryDirectory() {
        const char *dir = std::getenv("TMPDIR");
        if ( dir == nullptr || dir[0] == '\0' ) {
            dir = "/tmp";
        }
        std::snprintf(path, sizeof(path), "%s/vitralTestXXXXXX", dir);
        if ( mkdtemp(path) == nullptr ) {
            path[0] = '\0';
        }
    }

    ~TemporaryDirectory() {
        if ( path[0] != '\0' ) {
            const std::string command = std::string("rm -rf '") + path + "'";
            if ( std::system(command.c_str()) != 0 ) {
                std::fprintf(stderr, "%s was not removed\n", path);
            }
        }
    }

    std::string child(const char *name) const { return std::string(path) + "/" + name; }

    std::string folder(const char *name) const {
        const std::string created = child(name);
        mkdir(created.c_str(), 0700);
        return created;
    }
};

void createFile(const std::string &name) {
    std::FILE *fd = std::fopen(name.c_str(), "w");
    if ( fd != nullptr ) {
        std::fputs("x", fd);
        std::fclose(fd);
    }
}

// The path of the located file, which is deleted ("" when there is none)
std::string takenPath(java::File *file) {
    if ( file == nullptr ) {
        return "";
    }
    const std::string path = file->getPath().c_str();
    delete file;
    return path;
}

} // namespace

TEST(FileLocatorTest, given_searchPaths_when_locatingAFile_then_givesItInTheFirstFolderThatHasIt)
{
    // 1. Arrange
    TemporaryDirectory temporary;
    const std::string empty = temporary.folder("empty");
    const std::string first = temporary.folder("first");
    const std::string second = temporary.folder("second");
    createFile(first + "/mfile.txt");
    createFile(second + "/mfile.txt");
    FileLocator locator;
    locator.addSearchPath(empty.c_str());
    locator.addSearchPath(first.c_str());
    locator.addSearchPath(second.c_str());

    // Action
    const std::string located = takenPath(locator.locate("mfile.txt"));
    java::File *missing = locator.locate("nofile.txt");

    // Assert
    EXPECT_EQ(3, locator.getSearchPaths().size());
    EXPECT_EQ(first + "/mfile.txt", located);
    EXPECT_EQ(nullptr, missing);
}

TEST(FileLocatorTest, given_readableName_when_locating_then_givesItWithoutSearching)
{
    // 1. Arrange
    TemporaryDirectory temporary;
    const std::string searched = temporary.folder("folder");
    const std::string file = temporary.child("mfile.txt");
    createFile(file);
    createFile(searched + "/mfile.txt");
    FileLocator locator;
    locator.addSearchPath(searched.c_str());

    // Action
    const std::string located = takenPath(locator.locate(file.c_str()));

    // Assert
    EXPECT_EQ(file, located);
}

TEST(FileLocatorTest, given_clearedSearchPaths_when_locatingAFileOfThem_then_givesNull)
{
    // 1. Arrange
    TemporaryDirectory temporary;
    const std::string searched = temporary.folder("folder");
    createFile(searched + "/mfile.txt");
    FileLocator locator;
    locator.addSearchPath(searched.c_str());

    // Action
    locator.clearSearchPaths();
    java::File *located = locator.locate("mfile.txt");

    // Assert
    EXPECT_EQ(0, locator.getSearchPaths().size());
    EXPECT_EQ(nullptr, located);
}
