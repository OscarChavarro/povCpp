#include <gtest/gtest.h>
#include "java/lang/IllegalArgumentException.h"
#include "java/lang/IndexOutOfBoundsException.h"
#include "java/nio/BufferUnderflowException.h"
#include "java/nio/ByteBuffer.h"

TEST(ByteBufferTest, FlipLeavesWhatWasWritten)
{
    // 1. Arrange
    unsigned char bytes[] = {1, 2, 3, 4, 5};
    unsigned char copy[] = {0, 0, 0, 0};
    java::ByteBuffer buffer = java::ByteBuffer::wrap(bytes, 5);

    // Action
    buffer.position(3);
    buffer.flip();
    buffer.get(copy, 1, 2);

    // Assert
    EXPECT_EQ(5, buffer.capacity());
    EXPECT_EQ(3, buffer.limit());
    EXPECT_EQ(2, buffer.position());
    EXPECT_EQ(1, buffer.remaining());
    EXPECT_TRUE(buffer.hasRemaining());
    EXPECT_EQ(0, copy[0]);
    EXPECT_EQ(1, copy[1]);
    EXPECT_EQ(2, copy[2]);
    EXPECT_EQ(0, copy[3]);
    EXPECT_EQ(bytes, buffer.array());

    // Action
    buffer.clear();

    // Assert
    EXPECT_EQ(0, buffer.position());
    EXPECT_EQ(5, buffer.limit());
}

TEST(ByteBufferTest, LimitTakesThePositionWithIt)
{
    // 1. Arrange
    unsigned char bytes[5] = {};
    java::ByteBuffer buffer = java::ByteBuffer::wrap(bytes, 5);
    buffer.position(4);

    // Action
    buffer.limit(2);

    // Assert
    EXPECT_EQ(2, buffer.position());
    EXPECT_FALSE(buffer.hasRemaining());
}

TEST(ByteBufferTest, RangesAreChecked)
{
    // 1. Arrange
    unsigned char bytes[5] = {};
    unsigned char copy[8];
    java::ByteBuffer buffer = java::ByteBuffer::wrap(bytes, 5);

    // Action / Assert
    EXPECT_THROW(java::ByteBuffer::wrap(bytes, -1), java::IndexOutOfBoundsException);
    EXPECT_THROW(buffer.position(-1), java::IllegalArgumentException);
    EXPECT_THROW(buffer.position(6), java::IllegalArgumentException);
    EXPECT_THROW(buffer.limit(-1), java::IllegalArgumentException);
    EXPECT_THROW(buffer.limit(6), java::IllegalArgumentException);
    EXPECT_THROW(buffer.get(copy, -1, 1), java::IndexOutOfBoundsException);
    EXPECT_THROW(buffer.get(copy, 0, 6), java::BufferUnderflowException);
    EXPECT_EQ(0, buffer.position());
}
