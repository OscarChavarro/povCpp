#include <gtest/gtest.h>

#include "java/io/ByteArrayInputStream.h"
#include "java/io/ByteArrayOutputStream.h"

TEST(ByteArrayStreamsTest, inputReadsWithoutCopying)
{
    // 1. Arrange
    unsigned char bytes[] = {10, 20, 30, 40, 50};
    java::ByteArrayInputStream is(bytes, 1, 3);
    bytes[2] = 31;

    // Action
    const int available = is.available();
    const int readValue1 = is.read();
    const int readValue2 = is.read();
    is.mark(0);
    const int readValue3 = is.read();
    const int readValue4 = is.read();
    is.reset();
    const int readValue5 = is.read();
    const long skipped = is.skip(5);

    // Assert
    EXPECT_EQ(3, available);
    EXPECT_EQ(20, readValue1);
    EXPECT_EQ(31, readValue2);
    EXPECT_EQ(40, readValue3);
    EXPECT_EQ(-1, readValue4);
    EXPECT_EQ(40, readValue5);
    EXPECT_EQ(0, skipped);
}

TEST(ByteArrayStreamsTest, inputBlockReads)
{
    // 1. Arrange
    const unsigned char bytes[] = {1, 2, 3};
    java::ByteArrayInputStream is(bytes, 3);
    unsigned char buffer[4] = {0, 0, 0, 0};

    // Action
    const int readValue1 = is.read(buffer, 1, 2);

    // Assert
    EXPECT_EQ(2, readValue1);
    EXPECT_EQ(1, buffer[1]);

    // Action
    const int readValue2 = is.read(buffer, 0, 4);

    // Assert
    EXPECT_EQ(1, readValue2);
    EXPECT_EQ(3, buffer[0]);

    // Action
    const int readValue3 = is.read(buffer, 0, 4);
    // As in Java, closing has no effect
    is.close();
    const int readValue4 = is.read();

    // Assert
    EXPECT_EQ(-1, readValue3);
    EXPECT_EQ(-1, readValue4);
}

TEST(ByteArrayStreamsTest, outputGrows)
{
    // 1. Arrange
    java::ByteArrayOutputStream os(1);
    unsigned char block[100];
    for ( int i = 0; i < 100; i++ ) {
        block[i] = static_cast<unsigned char>(i);
    }

    // Action
    os.write(7);
    os.write(block, 10, 90);
    const unsigned char* bytes1 = os.toByteArray();
    const unsigned char* bytes2 = os.toByteArray();
    const unsigned char* bytes3 = os.toByteArray();

    // Assert
    EXPECT_EQ(91, os.size());
    EXPECT_EQ(7, bytes1[0]);
    EXPECT_EQ(10, bytes2[1]);
    EXPECT_EQ(99, bytes3[90]);

    // Action
    os.reset();

    // Assert
    EXPECT_EQ(0, os.size());
}
