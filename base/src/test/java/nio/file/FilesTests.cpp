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

TEST(FilesTests, pathNames) {
    const char *names[][2] = {
        {"", ""}, {"/", "/"}, {"//", "/"}, {"a", "a"}, {"a/", "a"}, {"a//b", "a/b"},
        {"/a//b///", "/a/b"}, {"./a", "./a"}, {"a/../b", "a/../b"}
    };
    for ( const auto &name : names ) {
        EXPECT_STREQ(name[1], java::Path::of(name[0]).toString().c_str());
        EXPECT_STREQ(name[1], java::File(name[0]).toPath().toString().c_str());
    }
}

TEST(FilesTests, deleteIfExists) {
    const java::String dir = newDirectory();
    EXPECT_FALSE(deleteIfExists(dir + "/none"));
    touch(dir + "/f");
    EXPECT_TRUE(deleteIfExists(dir + "/f"));
    EXPECT_FALSE(java::File(dir + "/f").exists());
    EXPECT_FALSE(deleteIfExists(dir + "/f"));
    touch(dir + "/f");
    EXPECT_TRUE(deleteIfExists(dir + "/f/"));
    touch(dir + "/f");
    EXPECT_THROW(deleteIfExists(dir + "/f/x"), java::IOException);
    EXPECT_THROW(deleteIfExists(dir), java::IOException);
    EXPECT_THROW(deleteIfExists(""), java::IOException);
    EXPECT_TRUE(deleteIfExists(dir + "/f"));
    EXPECT_TRUE(deleteIfExists(dir));
    EXPECT_FALSE(java::File(dir).exists());
}

TEST(FilesTests, renameTo) {
    const java::String dir = newDirectory();
    const java::File f(dir + "/f");
    const java::File g(dir + "/g");
    EXPECT_FALSE(f.renameTo(g));
    touch(f.getPath());
    EXPECT_TRUE(f.renameTo(g));
    EXPECT_FALSE(f.exists());
    EXPECT_TRUE(g.exists());
    touch(f.getPath());
    EXPECT_TRUE(g.renameTo(f));
    EXPECT_FALSE(g.exists());
    EXPECT_TRUE(f.renameTo(f));
    EXPECT_TRUE(java::File(dir + "/f/").renameTo(g));
    EXPECT_FALSE(g.renameTo(java::File(dir)));
    EXPECT_FALSE(g.renameTo(java::File("")));
    EXPECT_FALSE(java::File("").renameTo(f));
    EXPECT_FALSE(g.renameTo(java::File(dir + "/none/g")));
    EXPECT_TRUE(deleteIfExists(g.getPath()));
    EXPECT_TRUE(deleteIfExists(dir));
}

TEST(FilesTests, readString) {
    const java::String dir = newDirectory();
    const java::String name = dir + "/f";
    EXPECT_THROW(java::Files::readString(java::Path::of(name)), java::IOException);
    EXPECT_THROW(java::Files::readString(java::Path::of(dir)), java::IOException);
    EXPECT_THROW(java::Files::readString(java::Path::of("")), java::IOException);
    touch(name);
    EXPECT_STREQ("", java::Files::readString(java::Path::of(name)).c_str());
    {
        java::FileOutputStream os(name.c_str());
        for ( int i = 0; i < 5000; i++ ) {
            os.write('a' + i % 26);
        }
        os.close();
    }
    const java::String text = java::Files::readString(java::Path::of(name));
    EXPECT_EQ(5000, text.length());
    EXPECT_EQ('a' + 4999 % 26, text.charAt(4999));
    EXPECT_TRUE(deleteIfExists(name));
    EXPECT_TRUE(deleteIfExists(dir));
}
