#include <gtest/gtest.h>

#include "java/io/ByteArrayInputStream.h"
#include "java/io/ByteArrayOutputStream.h"

TEST(ByteArrayStreamsTests, inputReadsWithoutCopying)
{
    unsigned char bytes[] = {10, 20, 30, 40, 50};
    java::ByteArrayInputStream is(bytes, 1, 3);
    EXPECT_EQ(3, is.available());
    EXPECT_EQ(20, is.read());
    bytes[2] = 31;
    EXPECT_EQ(31, is.read());
    is.mark(0);
    EXPECT_EQ(40, is.read());
    EXPECT_EQ(-1, is.read());
    is.reset();
    EXPECT_EQ(40, is.read());
    EXPECT_EQ(0, is.skip(5));
}

TEST(ByteArrayStreamsTests, inputBlockReads)
{
    const unsigned char bytes[] = {1, 2, 3};
    java::ByteArrayInputStream is(bytes, 3);
    unsigned char buffer[4] = {0, 0, 0, 0};
    EXPECT_EQ(2, is.read(buffer, 1, 2));
    EXPECT_EQ(1, buffer[1]);
    EXPECT_EQ(1, is.read(buffer, 0, 4));
    EXPECT_EQ(3, buffer[0]);
    EXPECT_EQ(-1, is.read(buffer, 0, 4));
    // As in Java, closing has no effect
    is.close();
    EXPECT_EQ(-1, is.read());
}

TEST(ByteArrayStreamsTests, outputGrows)
{
    java::ByteArrayOutputStream os(1);
    unsigned char block[100];
    for ( int i = 0; i < 100; i++ ) {
        block[i] = static_cast<unsigned char>(i);
    }
    os.write(7);
    os.write(block, 10, 90);
    EXPECT_EQ(91, os.size());
    EXPECT_EQ(7, os.toByteArray()[0]);
    EXPECT_EQ(10, os.toByteArray()[1]);
    EXPECT_EQ(99, os.toByteArray()[90]);
    os.reset();
    EXPECT_EQ(0, os.size());
}
