#include <gtest/gtest.h>

#include "java/io/IOException.h"
#include "java/io/RandomAccessFile.h"
#include "java/lang/IllegalArgumentException.h"
#include "java/io/TemporaryFile.h"

TEST(RandomAccessFileTests, missingFileInReadMode)
{
    java::RandomAccessFile f("/nonexistent/vitral/file", "r");
    EXPECT_FALSE(f.getFD().valid());
    EXPECT_FALSE(f.getChannel()->isOpen());
    EXPECT_THROW(f.read(), java::IOException);
    EXPECT_THROW(f.length(), java::IOException);
    f.close();
}

TEST(RandomAccessFileTests, unknownMode)
{
    EXPECT_THROW(java::RandomAccessFile("/nonexistent/vitral/file", "w"), java::IllegalArgumentException);
}

TEST(RandomAccessFileTests, readAtAnyPosition)
{
    const unsigned char bytes[] = {'P', 'W', 'A', 'D', 2, 0, 0, 0, 16, 0, 0, 0};
    TemporaryFile file;
    file.write(bytes, 12);
    java::RandomAccessFile f(file.name(), "r");
    ASSERT_TRUE(f.getFD().valid());
    EXPECT_EQ(12, f.length());
    f.seek(8);
    EXPECT_EQ(16, f.read());
    EXPECT_EQ(3, f.skipBytes(5));
    EXPECT_EQ(12, f.getFilePointer());
    EXPECT_EQ(-1, f.read());
    f.seek(0);
    unsigned char id[4];
    ASSERT_EQ(4, f.read(id, 0, 4));
    EXPECT_EQ('P', id[0]);
    EXPECT_EQ('D', id[3]);
    EXPECT_EQ(4, f.getChannel()->position());
    f.getChannel()->position(1);
    EXPECT_EQ('W', f.read());
    EXPECT_THROW(f.write(1), java::IOException);
    EXPECT_THROW(f.seek(-1), java::IOException);
    f.close();
    EXPECT_FALSE(f.getFD().valid());
    EXPECT_THROW(f.getFilePointer(), java::IOException);
}

TEST(RandomAccessFileTests, readWriteMode)
{
    TemporaryFile file;
    const unsigned char first[] = {4, 3, 2, 1, 0xfb, 0xff, 0xff, 0xff};
    {
        java::RandomAccessFile f(file.name(), "rw");
        ASSERT_TRUE(f.getFD().valid());
        f.write(first, 0, 8);
        f.seek(0);
        EXPECT_EQ(4, f.read());
        f.write(9);   // write right after a read
        EXPECT_EQ(2, f.getFilePointer());
        EXPECT_EQ(8, f.length());
    }
    {
        // "rw" does not truncate
        java::RandomAccessFile f(file.name(), "rw");
        EXPECT_EQ(8, f.length());
        EXPECT_EQ(4, f.read());
        EXPECT_EQ(9, f.read());
        f.seek(4);
        EXPECT_EQ(0xfb, f.read());
        f.setLength(2);
        EXPECT_EQ(2, f.length());
        EXPECT_EQ(2, f.getFilePointer());
    }
}
