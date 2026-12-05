#include <cstdlib>
#include <cstring>

#include <gtest/gtest.h>

#include "java/io/ByteArrayInputStream.h"
#include "java/io/ByteArrayOutputStream.h"
#include "java/io/FileInputStream.h"
#include "java/io/FileOutputStream.h"
#include "vsdk/toolkit/io/PersistenceElement.h"
#include "java/io/TemporaryFile.h"

// Signed and unsigned values at their limits, in both byte orders

TEST(PersistenceElementTest, signedAndUnsigned16)
{
    // 1. Arrange
    const unsigned char bytes[] = {0xff, 0x7f, 0x00, 0x80, 0xff, 0xff};
    java::ByteArrayInputStream is(bytes, 6);
    int value = 0;
    java::ByteArrayInputStream be(bytes, 6);

    // Action
    const int unsignedShortLE1 = PersistenceElement::byteArray2unsignedShortLE(bytes, 0);
    const int unsignedShortLE2 = PersistenceElement::byteArray2unsignedShortLE(bytes, 2);
    const int unsignedShortLE3 = PersistenceElement::byteArray2unsignedShortLE(bytes, 4);
    const int unsignedShortBE1 = PersistenceElement::byteArray2unsignedShortBE(bytes, 0);
    const int unsignedShortBE2 = PersistenceElement::byteArray2unsignedShortBE(bytes, 2);
    const int int16Read1 = PersistenceElement::readInt16LE(is, &value);

    // Assert
    EXPECT_EQ(0x7fff, unsignedShortLE1);
    EXPECT_EQ(0x8000, unsignedShortLE2);
    EXPECT_EQ(0xffff, unsignedShortLE3);
    EXPECT_EQ(0xff7f, unsignedShortBE1);
    EXPECT_EQ(0x0080, unsignedShortBE2);
    ASSERT_EQ(PERSISTENCE_OK, int16Read1);
    EXPECT_EQ(32767, value);

    // Action
    const int int16Read2 = PersistenceElement::readInt16LE(is, &value);

    // Assert
    ASSERT_EQ(PERSISTENCE_OK, int16Read2);
    EXPECT_EQ(-32768, value);

    // Action
    const int unsignedInt16LERead = PersistenceElement::readUnsignedInt16LE(is, &value);

    // Assert
    ASSERT_EQ(PERSISTENCE_OK, unsignedInt16LERead);
    EXPECT_EQ(65535, value);

    // Action
    const int int16Read3 = PersistenceElement::readInt16LE(is, &value);

    // Assert
    EXPECT_EQ(PERSISTENCE_END_OF_STREAM, int16Read3);
    EXPECT_EQ(65535, value);

    // Action
    const int int16BERead = PersistenceElement::readInt16BE(be, &value);

    // Assert
    ASSERT_EQ(PERSISTENCE_OK, int16BERead);
    EXPECT_EQ(-129, value);

    // Action
    const int unsignedInt16BERead = PersistenceElement::readUnsignedInt16BE(be, &value);

    // Assert
    ASSERT_EQ(PERSISTENCE_OK, unsignedInt16BERead);
    EXPECT_EQ(0x0080, value);
}

TEST(PersistenceElementTest, signedAndUnsigned32)
{
    // 1. Arrange
    const unsigned char bytes[] = {0xff, 0xff, 0xff, 0x7f, 0x00, 0x00, 0x00, 0x80, 0xff, 0xff, 0xff, 0xff};
    java::ByteArrayInputStream is(bytes, 12);
    int value = 0;
    unsigned int bits = 0;
    java::ByteArrayInputStream be(bytes, 12);

    // Action
    const int signedIntLE1 = PersistenceElement::byteArray2signedIntLE(bytes, 0);
    const int signedIntLE2 = PersistenceElement::byteArray2signedIntLE(bytes, 4);
    const int signedIntLE3 = PersistenceElement::byteArray2signedIntLE(bytes, 8);
    const unsigned int byteArray2unsignedIntLE1 =
        PersistenceElement::byteArray2unsignedIntLE(bytes, 8);
    const unsigned int byteArray2unsignedIntLE2 =
        PersistenceElement::byteArray2unsignedIntLE(bytes, 4);
    const int signedIntBE = PersistenceElement::byteArray2signedIntBE(bytes, 0);
    const unsigned int byteArray2unsignedIntBE =
        PersistenceElement::byteArray2unsignedIntBE(bytes, 4);
    const int int32Read1 = PersistenceElement::readInt32LE(is, &value);

    // Assert
    EXPECT_EQ(2147483647, signedIntLE1);
    EXPECT_EQ(-2147483647 - 1, signedIntLE2);
    EXPECT_EQ(-1, signedIntLE3);
    EXPECT_EQ(0xffffffffU, byteArray2unsignedIntLE1);
    EXPECT_EQ(0x80000000U, byteArray2unsignedIntLE2);
    EXPECT_EQ(-129, signedIntBE);
    EXPECT_EQ(0x00000080U, byteArray2unsignedIntBE);
    ASSERT_EQ(PERSISTENCE_OK, int32Read1);
    EXPECT_EQ(2147483647, value);

    // Action
    const int int32Read2 = PersistenceElement::readInt32LE(is, &value);

    // Assert
    ASSERT_EQ(PERSISTENCE_OK, int32Read2);
    EXPECT_EQ(-2147483647 - 1, value);

    // Action
    const int unsignedInt32LERead = PersistenceElement::readUnsignedInt32LE(is, &bits);

    // Assert
    ASSERT_EQ(PERSISTENCE_OK, unsignedInt32LERead);
    EXPECT_EQ(0xffffffffU, bits);

    // Action
    const int int32Read3 = PersistenceElement::readInt32LE(is, &value);
    const int int32BERead = PersistenceElement::readInt32BE(be, &value);

    // Assert
    EXPECT_EQ(PERSISTENCE_END_OF_STREAM, int32Read3);
    ASSERT_EQ(PERSISTENCE_OK, int32BERead);
    EXPECT_EQ(-129, value);

    // Action
    const int unsignedInt32BERead = PersistenceElement::readUnsignedInt32BE(be, &bits);

    // Assert
    ASSERT_EQ(PERSISTENCE_OK, unsignedInt32BERead);
    EXPECT_EQ(0x00000080U, bits);
}

TEST(PersistenceElementTest, bytes)
{
    // 1. Arrange
    const unsigned char bytes[] = {0x80, 0x7f};
    java::ByteArrayInputStream is(bytes, 2);
    int value = 0;

    // Action
    const int signedByte = PersistenceElement::byteArray2signedByte(bytes, 0);
    const int unsignedByte = PersistenceElement::byteArray2unsignedByte(bytes, 0);
    const int int8Read1 = PersistenceElement::readInt8(is, &value);

    // Assert
    EXPECT_EQ(-128, signedByte);
    EXPECT_EQ(128, unsignedByte);
    ASSERT_EQ(PERSISTENCE_OK, int8Read1);
    EXPECT_EQ(-128, value);

    // Action
    const int unsignedInt8Read1 = PersistenceElement::readUnsignedInt8(is, &value);

    // Assert
    ASSERT_EQ(PERSISTENCE_OK, unsignedInt8Read1);
    EXPECT_EQ(127, value);

    // Action
    const int unsignedInt8Read2 = PersistenceElement::readUnsignedInt8(is, &value);
    const int int8Read2 = PersistenceElement::readInt8(is, nullptr);

    // Assert
    EXPECT_EQ(PERSISTENCE_END_OF_STREAM, unsignedInt8Read2);
    EXPECT_EQ(PERSISTENCE_INVALID_ARGUMENT, int8Read2);
}

// Writers and readers agree

TEST(PersistenceElementTest, writeThenRead)
{
    // 1. Arrange
    java::ByteArrayOutputStream os;
    unsigned char arr[4];
    int value = 0;
    unsigned int bits = 0;

    // Action
    PersistenceElement::writeInt32LE(os, -2);
    PersistenceElement::writeInt32BE(os, -2);
    PersistenceElement::writeUnsignedInt32LE(os, 0xfedcba98U);
    PersistenceElement::writeUnsignedInt32BE(os, 0xfedcba98U);
    PersistenceElement::writeUnsignedShortLE(os, 0xbeef);
    PersistenceElement::writeUnsignedShortBE(os, 0xbeef);
    PersistenceElement::signedInt2byteArrayLE(arr, 0, -2);

    // Assert
    ASSERT_EQ(20, os.size());
    EXPECT_EQ(0xfe, arr[0]);
    EXPECT_EQ(0xff, arr[3]);

    // Action
    java::ByteArrayInputStream is(os.toByteArray(), os.size());
    PersistenceElement::signedInt2byteArrayBE(arr, 0, -2);
    const int int32Read = PersistenceElement::readInt32LE(is, &value);

    // Assert
    EXPECT_EQ(0xff, arr[0]);
    EXPECT_EQ(0xfe, arr[3]);
    ASSERT_EQ(PERSISTENCE_OK, int32Read);
    EXPECT_EQ(-2, value);

    // Action
    const int int32BERead = PersistenceElement::readInt32BE(is, &value);

    // Assert
    ASSERT_EQ(PERSISTENCE_OK, int32BERead);
    EXPECT_EQ(-2, value);

    // Action
    const int unsignedInt32LERead = PersistenceElement::readUnsignedInt32LE(is, &bits);

    // Assert
    ASSERT_EQ(PERSISTENCE_OK, unsignedInt32LERead);
    EXPECT_EQ(0xfedcba98U, bits);

    // Action
    const int unsignedInt32BERead = PersistenceElement::readUnsignedInt32BE(is, &bits);

    // Assert
    ASSERT_EQ(PERSISTENCE_OK, unsignedInt32BERead);
    EXPECT_EQ(0xfedcba98U, bits);

    // Action
    const int unsignedInt16LERead = PersistenceElement::readUnsignedInt16LE(is, &value);

    // Assert
    ASSERT_EQ(PERSISTENCE_OK, unsignedInt16LERead);
    EXPECT_EQ(0xbeef, value);

    // Action
    const int unsignedInt16BERead = PersistenceElement::readUnsignedInt16BE(is, &value);

    // Assert
    ASSERT_EQ(PERSISTENCE_OK, unsignedInt16BERead);
    EXPECT_EQ(0xbeef, value);
}

// Short reads are reported, with the number of bytes read

TEST(PersistenceElementTest, shortRead)
{
    // 1. Arrange
    const unsigned char bytes[] = {1, 2, 3};
    java::ByteArrayInputStream is(bytes, 3);
    unsigned char buffer[8] = {9, 9, 9, 9, 9, 9, 9, 9};
    int got = -1;

    // Action
    const int bytesRead1 = PersistenceElement::readBytesChecked(is, buffer, 8, &got);
    const int bytesRead2 = PersistenceElement::readBytesChecked(is, nullptr, 1);

    // Assert
    EXPECT_EQ(PERSISTENCE_END_OF_STREAM, bytesRead1);
    EXPECT_EQ(3, got);
    EXPECT_EQ(3, buffer[2]);
    EXPECT_EQ(9, buffer[3]);
    EXPECT_EQ(PERSISTENCE_INVALID_ARGUMENT, bytesRead2);
}

TEST(PersistenceElementTest, missingFileIsAnError)
{
    // 1. Arrange
    java::FileInputStream is("/nonexistent/vitral/file");
    unsigned char buffer[4];
    java::FileOutputStream os("/nonexistent/vitral/file");

    // Action
    const int bytesRead = PersistenceElement::readBytesChecked(is, buffer, 4);

    // Assert
    EXPECT_EQ(PERSISTENCE_IO_ERROR, bytesRead);

    // Action
    const int writeStatus = PersistenceElement::writeBytesChecked(os, buffer, 4);

    // Assert
    EXPECT_EQ(PERSISTENCE_IO_ERROR, writeStatus);

    // Action
    const int flushStatus = PersistenceElement::flushChecked(os);

    // Assert
    EXPECT_EQ(PERSISTENCE_IO_ERROR, flushStatus);

    // Action
    const int closeStatus = PersistenceElement::closeChecked(os);

    // Assert
    EXPECT_EQ(PERSISTENCE_IO_ERROR, closeStatus);
}

// A failed write (full device) is reported, not thrown

TEST(PersistenceElementTest, writeErrorIsAnError)
{
    // 1. Arrange
    java::FileOutputStream os("/dev/full");
    if ( !os.getFD().valid() ) {
        GTEST_SKIP() << "/dev/full is not available";
    }
    unsigned char buffer[8192] = {0};
    int status = PERSISTENCE_OK;

    // Action
    for ( int i = 0; i < 4 && status == PERSISTENCE_OK; i++ ) {
        status = PersistenceElement::writeBytesChecked(os, buffer, 8192);
    }
    if ( status == PERSISTENCE_OK ) {
        status = PersistenceElement::flushChecked(os);
    }

    // Assert
    EXPECT_EQ(PERSISTENCE_IO_ERROR, status);

    // Action
    PersistenceElement::closeChecked(os);
    const bool valid = os.getFD().valid();

    // Assert
    EXPECT_FALSE(valid);
}

// Positioning

TEST(PersistenceElementTest, seekTellSkipLength)
{
    // 1. Arrange
    const unsigned char bytes[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9};
    TemporaryFile file;
    java::ByteArrayInputStream bis(bytes, 10);
    file.write(bytes, 10);
    java::FileInputStream fis(file.name());
    java::InputStream *streams[2] = {&fis, &bis};

    // Action / Assert
    for ( int i = 0; i < 2; i++ ) {
        java::InputStream &is = *streams[i];
        long where = -1;
        long total = -1;
        ASSERT_EQ(PERSISTENCE_OK, PersistenceElement::length(is, &total));
        EXPECT_EQ(10, total);
        ASSERT_EQ(PERSISTENCE_OK, PersistenceElement::seek(is, 6));
        int value = 0;
        ASSERT_EQ(PERSISTENCE_OK, PersistenceElement::readUnsignedInt8(is, &value));
        EXPECT_EQ(6, value);
        ASSERT_EQ(PERSISTENCE_OK, PersistenceElement::tell(is, &where));
        EXPECT_EQ(7, where);
        ASSERT_EQ(PERSISTENCE_OK, PersistenceElement::skipBytes(is, 2));
        ASSERT_EQ(PERSISTENCE_OK, PersistenceElement::readUnsignedInt8(is, &value));
        EXPECT_EQ(9, value);
        EXPECT_EQ(PERSISTENCE_END_OF_STREAM, PersistenceElement::skipBytes(is, 1));
        ASSERT_EQ(PERSISTENCE_OK, PersistenceElement::seek(is, 0));
        ASSERT_EQ(PERSISTENCE_OK, PersistenceElement::readUnsignedInt8(is, &value));
        EXPECT_EQ(0, value);
        EXPECT_EQ(PERSISTENCE_INVALID_ARGUMENT, PersistenceElement::seek(is, -1));
    }
}

TEST(PersistenceElementTest, outputPosition)
{
    // 1. Arrange
    TemporaryFile file;
    java::FileOutputStream os(file.name());
    long where = -1;
    PersistenceElement::writeInt32LE(os, 7);
    java::ByteArrayOutputStream bos;

    // Action
    const int told1 = PersistenceElement::tellOutput(os, &where);

    // Assert
    ASSERT_EQ(PERSISTENCE_OK, told1);
    EXPECT_EQ(4, where);

    // Action
    const int sought1 = PersistenceElement::seekOutput(os, 1);

    // Assert
    ASSERT_EQ(PERSISTENCE_OK, sought1);

    // Action
    PersistenceElement::writeByte(os, 9);
    const int told2 = PersistenceElement::tellOutput(os, &where);

    // Assert
    ASSERT_EQ(PERSISTENCE_OK, told2);
    EXPECT_EQ(2, where);

    // Action
    os.close();
    const int told3 = PersistenceElement::tellOutput(os, &where);

    // Assert
    EXPECT_EQ(PERSISTENCE_IO_ERROR, told3);

    // Action
    PersistenceElement::writeUnsignedShortLE(bos, 1);
    const int told4 = PersistenceElement::tellOutput(bos, &where);

    // Assert
    ASSERT_EQ(PERSISTENCE_OK, told4);
    EXPECT_EQ(2, where);

    // Action
    const int sought2 = PersistenceElement::seekOutput(bos, 0);

    // Assert
    EXPECT_EQ(PERSISTENCE_NOT_SEEKABLE, sought2);
}

// Lines: '\r' dropped, an empty line is not the end, the last line may lack
// its '\n'

TEST(PersistenceElementTest, asciiLines)
{
    // 1. Arrange
    const char *text = "first\r\n\nlast";
    java::ByteArrayInputStream is(reinterpret_cast<const unsigned char *>(text), 12);
    java::String line;

    // Action
    const int lineRead1 = PersistenceElement::readAsciiLineChecked(is, &line);

    // Assert
    ASSERT_EQ(PERSISTENCE_OK, lineRead1);
    EXPECT_TRUE(line.equals("first"));

    // Action
    const int lineRead2 = PersistenceElement::readAsciiLineChecked(is, &line);

    // Assert
    ASSERT_EQ(PERSISTENCE_OK, lineRead2);
    EXPECT_TRUE(line.equals(""));

    // Action
    const int lineRead3 = PersistenceElement::readAsciiLineChecked(is, &line);

    // Assert
    ASSERT_EQ(PERSISTENCE_OK, lineRead3);
    EXPECT_TRUE(line.equals("last"));

    // Action
    const int lineRead4 = PersistenceElement::readAsciiLineChecked(is, &line);
    const int lineRead5 = PersistenceElement::readAsciiLineChecked(is, nullptr);

    // Assert
    EXPECT_EQ(PERSISTENCE_END_OF_STREAM, lineRead4);
    EXPECT_TRUE(line.equals("last"));
    EXPECT_EQ(PERSISTENCE_INVALID_ARGUMENT, lineRead5);
}

// Strings of fixed size: `size` bytes and one more that is skipped

TEST(PersistenceElementTest, asciiFixedSizeString)
{
    // 1. Arrange
    const unsigned char bytes[] = {'w', 'h', 'e', 'e', 'l', 0, 'a', 'b', 0, 0, 7, 42};
    java::ByteArrayInputStream is(bytes, 12);

    // Action
    char *text = PersistenceElement::readAsciiFixedSizeString(is, 5);

    // Assert
    ASSERT_NE(nullptr, text);
    EXPECT_STREQ("wheel", text);

    // Action
    std::free(text);
    const int available = is.available();
    // Padded with null characters
    text = PersistenceElement::readAsciiFixedSizeString(is, 4);

    // Assert
    EXPECT_EQ(6, available);
    ASSERT_NE(nullptr, text);
    EXPECT_EQ(0, std::memcmp("ab\0\0", text, 5));

    // Action
    std::free(text);
    const int readValue = is.read();

    // Assert
    EXPECT_EQ(42, readValue);
}

TEST(PersistenceElementTest, asciiFixedSizeStringWithoutSize)
{
    // 1. Arrange
    const unsigned char bytes[] = {1, 2};
    java::ByteArrayInputStream is(bytes, 2);

    // Action
    char *text = PersistenceElement::readAsciiFixedSizeString(is, 0);

    // Assert
    ASSERT_NE(nullptr, text);
    EXPECT_STREQ("", text);

    // Action
    std::free(text);
    text = PersistenceElement::readAsciiFixedSizeString(is, -1);

    // Assert
    ASSERT_NE(nullptr, text);
    EXPECT_STREQ("", text);

    // Action
    std::free(text);
    const int available = is.available();

    // Assert
    EXPECT_EQ(2, available);
}

// The bytes after the end of the stream are read as null characters

TEST(PersistenceElementTest, asciiFixedSizeStringAtTheEndOfTheStream)
{
    // 1. Arrange
    const unsigned char bytes[] = {'a', 'b', 'c'};
    java::ByteArrayInputStream is(bytes, 3);

    // Action
    char *text = PersistenceElement::readAsciiFixedSizeString(is, 6);

    // Assert
    ASSERT_NE(nullptr, text);
    EXPECT_EQ(0, std::memcmp("abc\0\0\0", text, 7));

    // Action
    std::free(text);
    const int readValue = is.read();

    // Assert
    EXPECT_EQ(-1, readValue);
}
