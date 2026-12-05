#include <cstdio>

#include <gtest/gtest.h>

#include "java/io/File.h"
#include "java/io/FileOutputStream.h"
#include "java/io/IOException.h"
#include "java/lang/System.h"
#include "java/nio/file/Files.h"
#include "java/nio/file/Path.h"

// The expected values are the ones of the JDK 17 in Linux.

namespace {

// A new directory in /tmp, with the files that each test leaves in it
// deleted by the test
java::String
newDirectory() {
    char name[64];
    std::snprintf(name, sizeof(name), "/tmp/vitralFiles%lld", java::System::nanoTime());
    EXPECT_TRUE(java::File(name).mkdirs());
    return name;
}

void
touch(const java::String &name) {
    java::FileOutputStream os(name.c_str());
    EXPECT_TRUE(os.getFD().valid());
}

bool
deleteIfExists(const java::String &name) {
    return java::Files::deleteIfExists(java::File(name).toPath());
}

}

TEST(FilesTest, pathNames) {
    // 1. Arrange
    const char *names[][2] = {
        {"", ""}, {"/", "/"}, {"//", "/"}, {"a", "a"}, {"a/", "a"}, {"a//b", "a/b"},
        {"/a//b///", "/a/b"}, {"./a", "./a"}, {"a/../b", "a/../b"}
    };

    // Action / Assert
    for ( const auto &name : names ) {
        EXPECT_STREQ(name[1], java::Path::of(name[0]).toString().c_str());
        EXPECT_STREQ(name[1], java::File(name[0]).toPath().toString().c_str());
    }
}

TEST(FilesTest, deleteIfExists) {
    // 1. Arrange
    const java::String dir = newDirectory();

    // Action
    const bool deleted1 = deleteIfExists(dir + "/none");

    // Assert
    EXPECT_FALSE(deleted1);

    // Action
    touch(dir + "/f");
    const bool deleted2 = deleteIfExists(dir + "/f");

    // Assert
    EXPECT_TRUE(deleted2);

    // Action
    const bool exists1 = java::File(dir + "/f").exists();

    // Assert
    EXPECT_FALSE(exists1);

    // Action
    const bool deleted3 = deleteIfExists(dir + "/f");

    // Assert
    EXPECT_FALSE(deleted3);

    // Action
    touch(dir + "/f");
    const bool deleted4 = deleteIfExists(dir + "/f/");

    // Assert
    EXPECT_TRUE(deleted4);

    // Action
    touch(dir + "/f");

    // Action / Assert
    EXPECT_THROW(deleteIfExists(dir + "/f/x"), java::IOException);
    EXPECT_THROW(deleteIfExists(dir), java::IOException);
    EXPECT_THROW(deleteIfExists(""), java::IOException);

    // Action
    const bool deleted5 = deleteIfExists(dir + "/f");

    // Assert
    EXPECT_TRUE(deleted5);

    // Action
    const bool deleted6 = deleteIfExists(dir);

    // Assert
    EXPECT_TRUE(deleted6);

    // Action
    const bool exists2 = java::File(dir).exists();

    // Assert
    EXPECT_FALSE(exists2);
}

TEST(FilesTest, renameTo) {
    // 1. Arrange
    const java::String dir = newDirectory();
    const java::File f(dir + "/f");
    const java::File g(dir + "/g");

    // Action
    const bool renamed1 = f.renameTo(g);

    // Assert
    EXPECT_FALSE(renamed1);

    // Action
    touch(f.getPath());
    const bool renamed2 = f.renameTo(g);

    // Assert
    EXPECT_TRUE(renamed2);

    // Action
    const bool exists1 = f.exists();

    // Assert
    EXPECT_FALSE(exists1);

    // Action
    const bool exists2 = g.exists();

    // Assert
    EXPECT_TRUE(exists2);

    // Action
    touch(f.getPath());
    const bool renamed3 = g.renameTo(f);

    // Assert
    EXPECT_TRUE(renamed3);

    // Action
    const bool exists3 = g.exists();

    // Assert
    EXPECT_FALSE(exists3);

    // Action
    const bool renamed4 = f.renameTo(f);

    // Assert
    EXPECT_TRUE(renamed4);

    // Action
    const bool renamed5 = java::File(dir + "/f/").renameTo(g);

    // Assert
    EXPECT_TRUE(renamed5);

    // Action
    const bool renamed6 = g.renameTo(java::File(dir));

    // Assert
    EXPECT_FALSE(renamed6);

    // Action
    const bool renamed7 = g.renameTo(java::File(""));

    // Assert
    EXPECT_FALSE(renamed7);

    // Action
    const bool renamed8 = java::File("").renameTo(f);

    // Assert
    EXPECT_FALSE(renamed8);

    // Action
    const bool renamed9 = g.renameTo(java::File(dir + "/none/g"));

    // Assert
    EXPECT_FALSE(renamed9);

    // Action
    const bool deleted1 = deleteIfExists(g.getPath());

    // Assert
    EXPECT_TRUE(deleted1);

    // Action
    const bool deleted2 = deleteIfExists(dir);

    // Assert
    EXPECT_TRUE(deleted2);
}

TEST(FilesTest, readString) {
    // 1. Arrange
    const java::String dir = newDirectory();
    const java::String name = dir + "/f";

    // Action / Assert
    EXPECT_THROW(java::Files::readString(java::Path::of(name)), java::IOException);
    EXPECT_THROW(java::Files::readString(java::Path::of(dir)), java::IOException);
    EXPECT_THROW(java::Files::readString(java::Path::of("")), java::IOException);

    // Action
    touch(name);
    const java::String contents = java::Files::readString(java::Path::of(name));

    // Assert
    EXPECT_STREQ("", contents.c_str());

    // Action
    {
        java::FileOutputStream os(name.c_str());
        for ( int i = 0; i < 5000; i++ ) {
            os.write('a' + i % 26);
        }
        os.close();
    }
    const java::String text = java::Files::readString(java::Path::of(name));

    // Assert
    EXPECT_EQ(5000, text.length());
    EXPECT_EQ('a' + 4999 % 26, text.charAt(4999));

    // Action
    const bool deleted1 = deleteIfExists(name);

    // Assert
    EXPECT_TRUE(deleted1);

    // Action
    const bool deleted2 = deleteIfExists(dir);

    // Assert
    EXPECT_TRUE(deleted2);
}
