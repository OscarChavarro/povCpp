#include <gtest/gtest.h>

#include "java/io/IOException.h"
#include "java/io/RandomAccessFile.h"
#include "java/lang/IllegalArgumentException.h"
#include "java/io/TemporaryFile.h"

TEST(RandomAccessFileTest, missingFileInReadMode)
{
    // 1. Arrange
    java::RandomAccessFile f("/nonexistent/vitral/file", "r");

    // Action
    const bool valid = f.getFD().valid();

    // Assert
    EXPECT_FALSE(valid);
    EXPECT_FALSE(f.getChannel()->isOpen());

    // Action / Assert
    EXPECT_THROW(f.read(), java::IOException);
    EXPECT_THROW(f.length(), java::IOException);

    f.close();
}

TEST(RandomAccessFileTest, unknownMode)
{
    // Action / Assert
    EXPECT_THROW(java::RandomAccessFile("/nonexistent/vitral/file", "w"), java::IllegalArgumentException);
}

TEST(RandomAccessFileTest, readAtAnyPosition)
{
    // 1. Arrange
    const unsigned char bytes[] = {'P', 'W', 'A', 'D', 2, 0, 0, 0, 16, 0, 0, 0};
    TemporaryFile file;
    unsigned char id[4];
    file.write(bytes, 12);

    // Action
    java::RandomAccessFile f(file.name(), "r");
    const bool valid1 = f.getFD().valid();

    // Assert
    ASSERT_TRUE(valid1);
    EXPECT_EQ(12, f.length());

    // Action
    f.seek(8);
    const int readValue1 = f.read();

    // Assert
    EXPECT_EQ(16, readValue1);

    // Action
    const int skipped = f.skipBytes(5);

    // Assert
    EXPECT_EQ(3, skipped);
    EXPECT_EQ(12, f.getFilePointer());

    // Action
    const int readValue2 = f.read();

    // Assert
    EXPECT_EQ(-1, readValue2);

    // Action
    f.seek(0);
    const int readValue3 = f.read(id, 0, 4);

    // Assert
    ASSERT_EQ(4, readValue3);
    EXPECT_EQ('P', id[0]);
    EXPECT_EQ('D', id[3]);

    // Action
    const long position = f.getChannel()->position();

    // Assert
    EXPECT_EQ(4, position);

    // Action
    f.getChannel()->position(1);
    const int readValue4 = f.read();

    // Assert
    EXPECT_EQ('W', readValue4);

    // Action / Assert
    EXPECT_THROW(f.write(1), java::IOException);
    EXPECT_THROW(f.seek(-1), java::IOException);

    // Action
    f.close();
    const bool valid2 = f.getFD().valid();

    // Assert
    EXPECT_FALSE(valid2);

    // Action / Assert
    EXPECT_THROW(f.getFilePointer(), java::IOException);
}

TEST(RandomAccessFileTest, readWriteMode)
{
    // 1. Arrange
    TemporaryFile file;
    const unsigned char first[] = {4, 3, 2, 1, 0xfb, 0xff, 0xff, 0xff};

    // Action / Assert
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
