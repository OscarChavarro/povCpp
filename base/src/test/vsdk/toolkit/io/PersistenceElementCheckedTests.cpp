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

TEST(PersistenceElementCheckedTests, signedAndUnsigned16)
{
    const unsigned char bytes[] = {0xff, 0x7f, 0x00, 0x80, 0xff, 0xff};
    EXPECT_EQ(0x7fff, PersistenceElement::byteArray2unsignedShortLE(bytes, 0));
    EXPECT_EQ(0x8000, PersistenceElement::byteArray2unsignedShortLE(bytes, 2));
    EXPECT_EQ(0xffff, PersistenceElement::byteArray2unsignedShortLE(bytes, 4));
    EXPECT_EQ(0xff7f, PersistenceElement::byteArray2unsignedShortBE(bytes, 0));
    EXPECT_EQ(0x0080, PersistenceElement::byteArray2unsignedShortBE(bytes, 2));

    java::ByteArrayInputStream is(bytes, 6);
    int value = 0;
    ASSERT_EQ(PERSISTENCE_OK, PersistenceElement::readInt16LE(is, &value));
    EXPECT_EQ(32767, value);
    ASSERT_EQ(PERSISTENCE_OK, PersistenceElement::readInt16LE(is, &value));
    EXPECT_EQ(-32768, value);
    ASSERT_EQ(PERSISTENCE_OK, PersistenceElement::readUnsignedInt16LE(is, &value));
    EXPECT_EQ(65535, value);
    EXPECT_EQ(PERSISTENCE_END_OF_STREAM, PersistenceElement::readInt16LE(is, &value));
    EXPECT_EQ(65535, value);

    java::ByteArrayInputStream be(bytes, 6);
    ASSERT_EQ(PERSISTENCE_OK, PersistenceElement::readInt16BE(be, &value));
    EXPECT_EQ(-129, value);
    ASSERT_EQ(PERSISTENCE_OK, PersistenceElement::readUnsignedInt16BE(be, &value));
    EXPECT_EQ(0x0080, value);
}

TEST(PersistenceElementCheckedTests, signedAndUnsigned32)
{
    const unsigned char bytes[] = {0xff, 0xff, 0xff, 0x7f, 0x00, 0x00, 0x00, 0x80, 0xff, 0xff, 0xff, 0xff};
    EXPECT_EQ(2147483647, PersistenceElement::byteArray2signedIntLE(bytes, 0));
    EXPECT_EQ(-2147483647 - 1, PersistenceElement::byteArray2signedIntLE(bytes, 4));
    EXPECT_EQ(-1, PersistenceElement::byteArray2signedIntLE(bytes, 8));
    EXPECT_EQ(0xffffffffU, PersistenceElement::byteArray2unsignedIntLE(bytes, 8));
    EXPECT_EQ(0x80000000U, PersistenceElement::byteArray2unsignedIntLE(bytes, 4));
    EXPECT_EQ(-129, PersistenceElement::byteArray2signedIntBE(bytes, 0));
    EXPECT_EQ(0x00000080U, PersistenceElement::byteArray2unsignedIntBE(bytes, 4));

    java::ByteArrayInputStream is(bytes, 12);
    int value = 0;
    unsigned int bits = 0;
    ASSERT_EQ(PERSISTENCE_OK, PersistenceElement::readInt32LE(is, &value));
    EXPECT_EQ(2147483647, value);
    ASSERT_EQ(PERSISTENCE_OK, PersistenceElement::readInt32LE(is, &value));
    EXPECT_EQ(-2147483647 - 1, value);
    ASSERT_EQ(PERSISTENCE_OK, PersistenceElement::readUnsignedInt32LE(is, &bits));
    EXPECT_EQ(0xffffffffU, bits);
    EXPECT_EQ(PERSISTENCE_END_OF_STREAM, PersistenceElement::readInt32LE(is, &value));

    java::ByteArrayInputStream be(bytes, 12);
    ASSERT_EQ(PERSISTENCE_OK, PersistenceElement::readInt32BE(be, &value));
    EXPECT_EQ(-129, value);
    ASSERT_EQ(PERSISTENCE_OK, PersistenceElement::readUnsignedInt32BE(be, &bits));
    EXPECT_EQ(0x00000080U, bits);
}

TEST(PersistenceElementCheckedTests, bytes)
{
    const unsigned char bytes[] = {0x80, 0x7f};
    EXPECT_EQ(-128, PersistenceElement::byteArray2signedByte(bytes, 0));
    EXPECT_EQ(128, PersistenceElement::byteArray2unsignedByte(bytes, 0));
    java::ByteArrayInputStream is(bytes, 2);
    int value = 0;
    ASSERT_EQ(PERSISTENCE_OK, PersistenceElement::readInt8(is, &value));
    EXPECT_EQ(-128, value);
    ASSERT_EQ(PERSISTENCE_OK, PersistenceElement::readUnsignedInt8(is, &value));
    EXPECT_EQ(127, value);
    EXPECT_EQ(PERSISTENCE_END_OF_STREAM, PersistenceElement::readUnsignedInt8(is, &value));
    EXPECT_EQ(PERSISTENCE_INVALID_ARGUMENT, PersistenceElement::readInt8(is, nullptr));
}

// Writers and readers agree

TEST(PersistenceElementCheckedTests, writeThenRead)
{
    java::ByteArrayOutputStream os;
    PersistenceElement::writeInt32LE(os, -2);
    PersistenceElement::writeInt32BE(os, -2);
    PersistenceElement::writeUnsignedInt32LE(os, 0xfedcba98U);
    PersistenceElement::writeUnsignedInt32BE(os, 0xfedcba98U);
    PersistenceElement::writeUnsignedShortLE(os, 0xbeef);
    PersistenceElement::writeUnsignedShortBE(os, 0xbeef);
    ASSERT_EQ(20, os.size());

    unsigned char arr[4];
    PersistenceElement::signedInt2byteArrayLE(arr, 0, -2);
    EXPECT_EQ(0xfe, arr[0]);
    EXPECT_EQ(0xff, arr[3]);
    PersistenceElement::signedInt2byteArrayBE(arr, 0, -2);
    EXPECT_EQ(0xff, arr[0]);
    EXPECT_EQ(0xfe, arr[3]);

    java::ByteArrayInputStream is(os.toByteArray(), os.size());
    int value = 0;
    unsigned int bits = 0;
    ASSERT_EQ(PERSISTENCE_OK, PersistenceElement::readInt32LE(is, &value));
    EXPECT_EQ(-2, value);
    ASSERT_EQ(PERSISTENCE_OK, PersistenceElement::readInt32BE(is, &value));
    EXPECT_EQ(-2, value);
    ASSERT_EQ(PERSISTENCE_OK, PersistenceElement::readUnsignedInt32LE(is, &bits));
    EXPECT_EQ(0xfedcba98U, bits);
    ASSERT_EQ(PERSISTENCE_OK, PersistenceElement::readUnsignedInt32BE(is, &bits));
    EXPECT_EQ(0xfedcba98U, bits);
    ASSERT_EQ(PERSISTENCE_OK, PersistenceElement::readUnsignedInt16LE(is, &value));
    EXPECT_EQ(0xbeef, value);
    ASSERT_EQ(PERSISTENCE_OK, PersistenceElement::readUnsignedInt16BE(is, &value));
    EXPECT_EQ(0xbeef, value);
}

// Short reads are reported, with the number of bytes read

TEST(PersistenceElementCheckedTests, shortRead)
{
    const unsigned char bytes[] = {1, 2, 3};
    java::ByteArrayInputStream is(bytes, 3);
    unsigned char buffer[8] = {9, 9, 9, 9, 9, 9, 9, 9};
    int got = -1;
    EXPECT_EQ(PERSISTENCE_END_OF_STREAM, PersistenceElement::readBytesChecked(is, buffer, 8, &got));
    EXPECT_EQ(3, got);
    EXPECT_EQ(3, buffer[2]);
    EXPECT_EQ(9, buffer[3]);
    EXPECT_EQ(PERSISTENCE_INVALID_ARGUMENT, PersistenceElement::readBytesChecked(is, nullptr, 1));
}

TEST(PersistenceElementCheckedTests, missingFileIsAnError)
{
    java::FileInputStream is("/nonexistent/vitral/file");
    unsigned char buffer[4];
    EXPECT_EQ(PERSISTENCE_IO_ERROR, PersistenceElement::readBytesChecked(is, buffer, 4));
    java::FileOutputStream os("/nonexistent/vitral/file");
    EXPECT_EQ(PERSISTENCE_IO_ERROR, PersistenceElement::writeBytesChecked(os, buffer, 4));
    EXPECT_EQ(PERSISTENCE_IO_ERROR, PersistenceElement::flushChecked(os));
    EXPECT_EQ(PERSISTENCE_IO_ERROR, PersistenceElement::closeChecked(os));
}

// A failed write (full device) is reported, not thrown

TEST(PersistenceElementCheckedTests, writeErrorIsAnError)
{
    java::FileOutputStream os("/dev/full");
    if ( !os.getFD().valid() ) {
        GTEST_SKIP() << "/dev/full is not available";
    }
    unsigned char buffer[8192] = {0};
    int status = PERSISTENCE_OK;
    for ( int i = 0; i < 4 && status == PERSISTENCE_OK; i++ ) {
        status = PersistenceElement::writeBytesChecked(os, buffer, 8192);
    }
    if ( status == PERSISTENCE_OK ) {
        status = PersistenceElement::flushChecked(os);
    }
    EXPECT_EQ(PERSISTENCE_IO_ERROR, status);
    PersistenceElement::closeChecked(os);
    EXPECT_FALSE(os.getFD().valid());
}

// Positioning

TEST(PersistenceElementCheckedTests, seekTellSkipLength)
{
    const unsigned char bytes[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9};
    TemporaryFile file;
    file.write(bytes, 10);

    java::FileInputStream fis(file.name());
    java::ByteArrayInputStream bis(bytes, 10);
    java::InputStream *streams[2] = {&fis, &bis};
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

TEST(PersistenceElementCheckedTests, outputPosition)
{
    TemporaryFile file;
    java::FileOutputStream os(file.name());
    long where = -1;
    PersistenceElement::writeInt32LE(os, 7);
    ASSERT_EQ(PERSISTENCE_OK, PersistenceElement::tellOutput(os, &where));
    EXPECT_EQ(4, where);

    ASSERT_EQ(PERSISTENCE_OK, PersistenceElement::seekOutput(os, 1));
    PersistenceElement::writeByte(os, 9);
    ASSERT_EQ(PERSISTENCE_OK, PersistenceElement::tellOutput(os, &where));
    EXPECT_EQ(2, where);
    os.close();
    EXPECT_EQ(PERSISTENCE_IO_ERROR, PersistenceElement::tellOutput(os, &where));

    java::ByteArrayOutputStream bos;
    PersistenceElement::writeUnsignedShortLE(bos, 1);
    ASSERT_EQ(PERSISTENCE_OK, PersistenceElement::tellOutput(bos, &where));
    EXPECT_EQ(2, where);
    EXPECT_EQ(PERSISTENCE_NOT_SEEKABLE, PersistenceElement::seekOutput(bos, 0));
}

// Lines: '\r' dropped, an empty line is not the end, the last line may lack
// its '\n'

TEST(PersistenceElementCheckedTests, asciiLines)
{
    const char *text = "first\r\n\nlast";
    java::ByteArrayInputStream is(reinterpret_cast<const unsigned char *>(text), 12);
    java::String line;
    ASSERT_EQ(PERSISTENCE_OK, PersistenceElement::readAsciiLineChecked(is, &line));
    EXPECT_TRUE(line.equals("first"));
    ASSERT_EQ(PERSISTENCE_OK, PersistenceElement::readAsciiLineChecked(is, &line));
    EXPECT_TRUE(line.equals(""));
    ASSERT_EQ(PERSISTENCE_OK, PersistenceElement::readAsciiLineChecked(is, &line));
    EXPECT_TRUE(line.equals("last"));
    EXPECT_EQ(PERSISTENCE_END_OF_STREAM, PersistenceElement::readAsciiLineChecked(is, &line));
    EXPECT_TRUE(line.equals("last"));
    EXPECT_EQ(PERSISTENCE_INVALID_ARGUMENT, PersistenceElement::readAsciiLineChecked(is, nullptr));
}

// Strings of fixed size: `size` bytes and one more that is skipped

TEST(PersistenceElementCheckedTests, asciiFixedSizeString)
{
    const unsigned char bytes[] = {'w', 'h', 'e', 'e', 'l', 0, 'a', 'b', 0, 0, 7, 42};
    java::ByteArrayInputStream is(bytes, 12);
    char *text = PersistenceElement::readAsciiFixedSizeString(is, 5);
    ASSERT_NE(nullptr, text);
    EXPECT_STREQ("wheel", text);
    std::free(text);
    EXPECT_EQ(6, is.available());

    // Padded with null characters
    text = PersistenceElement::readAsciiFixedSizeString(is, 4);
    ASSERT_NE(nullptr, text);
    EXPECT_EQ(0, std::memcmp("ab\0\0", text, 5));
    std::free(text);
    EXPECT_EQ(42, is.read());
}

TEST(PersistenceElementCheckedTests, asciiFixedSizeStringWithoutSize)
{
    const unsigned char bytes[] = {1, 2};
    java::ByteArrayInputStream is(bytes, 2);
    char *text = PersistenceElement::readAsciiFixedSizeString(is, 0);
    ASSERT_NE(nullptr, text);
    EXPECT_STREQ("", text);
    std::free(text);
    text = PersistenceElement::readAsciiFixedSizeString(is, -1);
    ASSERT_NE(nullptr, text);
    EXPECT_STREQ("", text);
    std::free(text);
    EXPECT_EQ(2, is.available());
}

// The bytes after the end of the stream are read as null characters

TEST(PersistenceElementCheckedTests, asciiFixedSizeStringAtTheEndOfTheStream)
{
    const unsigned char bytes[] = {'a', 'b', 'c'};
    java::ByteArrayInputStream is(bytes, 3);
    char *text = PersistenceElement::readAsciiFixedSizeString(is, 6);
    ASSERT_NE(nullptr, text);
    EXPECT_EQ(0, std::memcmp("abc\0\0\0", text, 7));
    std::free(text);
    EXPECT_EQ(-1, is.read());
}
