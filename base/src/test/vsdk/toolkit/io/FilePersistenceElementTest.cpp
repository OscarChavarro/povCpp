#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include <stdlib.h>

#include <gtest/gtest.h>

#include "java/io/ByteArrayInputStream.h"
#include "java/io/ByteArrayOutputStream.h"
#include "java/io/FileInputStream.h"
#include "java/io/File.h"
#include "java/io/FileOutputStream.h"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "java/io/TemporaryFile.h"

// Signed and unsigned values at their limits, in both byte orders

TEST(FilePersistenceElementTest, signedAndUnsigned16)
{
    // 1. Arrange
    const unsigned char bytes[] = {0xff, 0x7f, 0x00, 0x80, 0xff, 0xff};
    java::ByteArrayInputStream is(bytes, 6);
    int value = 0;
    java::ByteArrayInputStream be(bytes, 6);

    // Action
    const int unsignedShortLE1 = FilePersistenceElement::byteArray2unsignedShortLE(bytes, 0);
    const int unsignedShortLE2 = FilePersistenceElement::byteArray2unsignedShortLE(bytes, 2);
    const int unsignedShortLE3 = FilePersistenceElement::byteArray2unsignedShortLE(bytes, 4);
    const int unsignedShortBE1 = FilePersistenceElement::byteArray2unsignedShortBE(bytes, 0);
    const int unsignedShortBE2 = FilePersistenceElement::byteArray2unsignedShortBE(bytes, 2);
    const int int16Read1 = FilePersistenceElement::readInt16LE(is, &value);

    // Assert
    EXPECT_EQ(0x7fff, unsignedShortLE1);
    EXPECT_EQ(0x8000, unsignedShortLE2);
    EXPECT_EQ(0xffff, unsignedShortLE3);
    EXPECT_EQ(0xff7f, unsignedShortBE1);
    EXPECT_EQ(0x0080, unsignedShortBE2);
    ASSERT_EQ(PERSISTENCE_OK, int16Read1);
    EXPECT_EQ(32767, value);

    // Action
    const int int16Read2 = FilePersistenceElement::readInt16LE(is, &value);

    // Assert
    ASSERT_EQ(PERSISTENCE_OK, int16Read2);
    EXPECT_EQ(-32768, value);

    // Action
    const int unsignedInt16LERead = FilePersistenceElement::readUnsignedInt16LE(is, &value);

    // Assert
    ASSERT_EQ(PERSISTENCE_OK, unsignedInt16LERead);
    EXPECT_EQ(65535, value);

    // Action
    const int int16Read3 = FilePersistenceElement::readInt16LE(is, &value);

    // Assert
    EXPECT_EQ(PERSISTENCE_END_OF_STREAM, int16Read3);
    EXPECT_EQ(65535, value);

    // Action
    const int int16BERead = FilePersistenceElement::readInt16BE(be, &value);

    // Assert
    ASSERT_EQ(PERSISTENCE_OK, int16BERead);
    EXPECT_EQ(-129, value);

    // Action
    const int unsignedInt16BERead = FilePersistenceElement::readUnsignedInt16BE(be, &value);

    // Assert
    ASSERT_EQ(PERSISTENCE_OK, unsignedInt16BERead);
    EXPECT_EQ(0x0080, value);
}

TEST(FilePersistenceElementTest, signedAndUnsigned32)
{
    // 1. Arrange
    const unsigned char bytes[] = {0xff, 0xff, 0xff, 0x7f, 0x00, 0x00, 0x00, 0x80, 0xff, 0xff, 0xff, 0xff};
    java::ByteArrayInputStream is(bytes, 12);
    int value = 0;
    unsigned int bits = 0;
    java::ByteArrayInputStream be(bytes, 12);

    // Action
    const int signedIntLE1 = FilePersistenceElement::byteArray2signedIntLE(bytes, 0);
    const int signedIntLE2 = FilePersistenceElement::byteArray2signedIntLE(bytes, 4);
    const int signedIntLE3 = FilePersistenceElement::byteArray2signedIntLE(bytes, 8);
    const unsigned int byteArray2unsignedIntLE1 =
        FilePersistenceElement::byteArray2unsignedIntLE(bytes, 8);
    const unsigned int byteArray2unsignedIntLE2 =
        FilePersistenceElement::byteArray2unsignedIntLE(bytes, 4);
    const int signedIntBE = FilePersistenceElement::byteArray2signedIntBE(bytes, 0);
    const unsigned int byteArray2unsignedIntBE =
        FilePersistenceElement::byteArray2unsignedIntBE(bytes, 4);
    const int int32Read1 = FilePersistenceElement::readInt32LE(is, &value);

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
    const int int32Read2 = FilePersistenceElement::readInt32LE(is, &value);

    // Assert
    ASSERT_EQ(PERSISTENCE_OK, int32Read2);
    EXPECT_EQ(-2147483647 - 1, value);

    // Action
    const int unsignedInt32LERead = FilePersistenceElement::readUnsignedInt32LE(is, &bits);

    // Assert
    ASSERT_EQ(PERSISTENCE_OK, unsignedInt32LERead);
    EXPECT_EQ(0xffffffffU, bits);

    // Action
    const int int32Read3 = FilePersistenceElement::readInt32LE(is, &value);
    const int int32BERead = FilePersistenceElement::readInt32BE(be, &value);

    // Assert
    EXPECT_EQ(PERSISTENCE_END_OF_STREAM, int32Read3);
    ASSERT_EQ(PERSISTENCE_OK, int32BERead);
    EXPECT_EQ(-129, value);

    // Action
    const int unsignedInt32BERead = FilePersistenceElement::readUnsignedInt32BE(be, &bits);

    // Assert
    ASSERT_EQ(PERSISTENCE_OK, unsignedInt32BERead);
    EXPECT_EQ(0x00000080U, bits);
}

TEST(FilePersistenceElementTest, bytes)
{
    // 1. Arrange
    const unsigned char bytes[] = {0x80, 0x7f};
    java::ByteArrayInputStream is(bytes, 2);
    int value = 0;

    // Action
    const int signedByte = FilePersistenceElement::byteArray2signedByte(bytes, 0);
    const int unsignedByte = FilePersistenceElement::byteArray2unsignedByte(bytes, 0);
    const int int8Read1 = FilePersistenceElement::readInt8(is, &value);

    // Assert
    EXPECT_EQ(-128, signedByte);
    EXPECT_EQ(128, unsignedByte);
    ASSERT_EQ(PERSISTENCE_OK, int8Read1);
    EXPECT_EQ(-128, value);

    // Action
    const int unsignedInt8Read1 = FilePersistenceElement::readUnsignedInt8(is, &value);

    // Assert
    ASSERT_EQ(PERSISTENCE_OK, unsignedInt8Read1);
    EXPECT_EQ(127, value);

    // Action
    const int unsignedInt8Read2 = FilePersistenceElement::readUnsignedInt8(is, &value);
    const int int8Read2 = FilePersistenceElement::readInt8(is, nullptr);

    // Assert
    EXPECT_EQ(PERSISTENCE_END_OF_STREAM, unsignedInt8Read2);
    EXPECT_EQ(PERSISTENCE_INVALID_ARGUMENT, int8Read2);
}

// Writers and readers agree

TEST(FilePersistenceElementTest, writeThenRead)
{
    // 1. Arrange
    java::ByteArrayOutputStream os;
    unsigned char arr[4];
    int value = 0;
    unsigned int bits = 0;

    // Action
    FilePersistenceElement::writeInt32LE(os, -2);
    FilePersistenceElement::writeInt32BE(os, -2);
    FilePersistenceElement::writeUnsignedInt32LE(os, 0xfedcba98U);
    FilePersistenceElement::writeUnsignedInt32BE(os, 0xfedcba98U);
    FilePersistenceElement::writeUnsignedShortLE(os, 0xbeef);
    FilePersistenceElement::writeUnsignedShortBE(os, 0xbeef);
    FilePersistenceElement::signedInt2byteArrayLE(arr, 0, -2);

    // Assert
    ASSERT_EQ(20, os.size());
    EXPECT_EQ(0xfe, arr[0]);
    EXPECT_EQ(0xff, arr[3]);

    // Action
    java::ByteArrayInputStream is(os.toByteArray(), os.size());
    FilePersistenceElement::signedInt2byteArrayBE(arr, 0, -2);
    const int int32Read = FilePersistenceElement::readInt32LE(is, &value);

    // Assert
    EXPECT_EQ(0xff, arr[0]);
    EXPECT_EQ(0xfe, arr[3]);
    ASSERT_EQ(PERSISTENCE_OK, int32Read);
    EXPECT_EQ(-2, value);

    // Action
    const int int32BERead = FilePersistenceElement::readInt32BE(is, &value);

    // Assert
    ASSERT_EQ(PERSISTENCE_OK, int32BERead);
    EXPECT_EQ(-2, value);

    // Action
    const int unsignedInt32LERead = FilePersistenceElement::readUnsignedInt32LE(is, &bits);

    // Assert
    ASSERT_EQ(PERSISTENCE_OK, unsignedInt32LERead);
    EXPECT_EQ(0xfedcba98U, bits);

    // Action
    const int unsignedInt32BERead = FilePersistenceElement::readUnsignedInt32BE(is, &bits);

    // Assert
    ASSERT_EQ(PERSISTENCE_OK, unsignedInt32BERead);
    EXPECT_EQ(0xfedcba98U, bits);

    // Action
    const int unsignedInt16LERead = FilePersistenceElement::readUnsignedInt16LE(is, &value);

    // Assert
    ASSERT_EQ(PERSISTENCE_OK, unsignedInt16LERead);
    EXPECT_EQ(0xbeef, value);

    // Action
    const int unsignedInt16BERead = FilePersistenceElement::readUnsignedInt16BE(is, &value);

    // Assert
    ASSERT_EQ(PERSISTENCE_OK, unsignedInt16BERead);
    EXPECT_EQ(0xbeef, value);
}

// Short reads are reported, with the number of bytes read

TEST(FilePersistenceElementTest, shortRead)
{
    // 1. Arrange
    const unsigned char bytes[] = {1, 2, 3};
    java::ByteArrayInputStream is(bytes, 3);
    unsigned char buffer[8] = {9, 9, 9, 9, 9, 9, 9, 9};
    int got = -1;

    // Action
    const int bytesRead1 = FilePersistenceElement::readBytesChecked(is, buffer, 8, &got);
    const int bytesRead2 = FilePersistenceElement::readBytesChecked(is, nullptr, 1);

    // Assert
    EXPECT_EQ(PERSISTENCE_END_OF_STREAM, bytesRead1);
    EXPECT_EQ(3, got);
    EXPECT_EQ(3, buffer[2]);
    EXPECT_EQ(9, buffer[3]);
    EXPECT_EQ(PERSISTENCE_INVALID_ARGUMENT, bytesRead2);
}

TEST(FilePersistenceElementTest, missingFileIsAnError)
{
    // 1. Arrange
    java::FileInputStream is("/nonexistent/vitral/file");
    unsigned char buffer[4];
    java::FileOutputStream os("/nonexistent/vitral/file");

    // Action
    const int bytesRead = FilePersistenceElement::readBytesChecked(is, buffer, 4);

    // Assert
    EXPECT_EQ(PERSISTENCE_IO_ERROR, bytesRead);

    // Action
    const int writeStatus = FilePersistenceElement::writeBytesChecked(os, buffer, 4);

    // Assert
    EXPECT_EQ(PERSISTENCE_IO_ERROR, writeStatus);

    // Action
    const int flushStatus = FilePersistenceElement::flushChecked(os);

    // Assert
    EXPECT_EQ(PERSISTENCE_IO_ERROR, flushStatus);

    // Action
    const int closeStatus = FilePersistenceElement::closeChecked(os);

    // Assert
    EXPECT_EQ(PERSISTENCE_IO_ERROR, closeStatus);
}

// A failed write (full device) is reported, not thrown

TEST(FilePersistenceElementTest, writeErrorIsAnError)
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
        status = FilePersistenceElement::writeBytesChecked(os, buffer, 8192);
    }
    if ( status == PERSISTENCE_OK ) {
        status = FilePersistenceElement::flushChecked(os);
    }

    // Assert
    EXPECT_EQ(PERSISTENCE_IO_ERROR, status);

    // Action
    FilePersistenceElement::closeChecked(os);
    const bool valid = os.getFD().valid();

    // Assert
    EXPECT_FALSE(valid);
}

// Positioning

TEST(FilePersistenceElementTest, seekTellSkipLength)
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
        ASSERT_EQ(PERSISTENCE_OK, FilePersistenceElement::length(is, &total));
        EXPECT_EQ(10, total);
        ASSERT_EQ(PERSISTENCE_OK, FilePersistenceElement::seek(is, 6));
        int value = 0;
        ASSERT_EQ(PERSISTENCE_OK, FilePersistenceElement::readUnsignedInt8(is, &value));
        EXPECT_EQ(6, value);
        ASSERT_EQ(PERSISTENCE_OK, FilePersistenceElement::tell(is, &where));
        EXPECT_EQ(7, where);
        ASSERT_EQ(PERSISTENCE_OK, FilePersistenceElement::skipBytes(is, 2));
        ASSERT_EQ(PERSISTENCE_OK, FilePersistenceElement::readUnsignedInt8(is, &value));
        EXPECT_EQ(9, value);
        EXPECT_EQ(PERSISTENCE_END_OF_STREAM, FilePersistenceElement::skipBytes(is, 1));
        ASSERT_EQ(PERSISTENCE_OK, FilePersistenceElement::seek(is, 0));
        ASSERT_EQ(PERSISTENCE_OK, FilePersistenceElement::readUnsignedInt8(is, &value));
        EXPECT_EQ(0, value);
        EXPECT_EQ(PERSISTENCE_INVALID_ARGUMENT, FilePersistenceElement::seek(is, -1));
    }
}

TEST(FilePersistenceElementTest, outputPosition)
{
    // 1. Arrange
    TemporaryFile file;
    java::FileOutputStream os(file.name());
    long where = -1;
    FilePersistenceElement::writeInt32LE(os, 7);
    java::ByteArrayOutputStream bos;

    // Action
    const int told1 = FilePersistenceElement::tellOutput(os, &where);

    // Assert
    ASSERT_EQ(PERSISTENCE_OK, told1);
    EXPECT_EQ(4, where);

    // Action
    const int sought1 = FilePersistenceElement::seekOutput(os, 1);

    // Assert
    ASSERT_EQ(PERSISTENCE_OK, sought1);

    // Action
    FilePersistenceElement::writeByte(os, 9);
    const int told2 = FilePersistenceElement::tellOutput(os, &where);

    // Assert
    ASSERT_EQ(PERSISTENCE_OK, told2);
    EXPECT_EQ(2, where);

    // Action
    os.close();
    const int told3 = FilePersistenceElement::tellOutput(os, &where);

    // Assert
    EXPECT_EQ(PERSISTENCE_IO_ERROR, told3);

    // Action
    FilePersistenceElement::writeUnsignedShortLE(bos, 1);
    const int told4 = FilePersistenceElement::tellOutput(bos, &where);

    // Assert
    ASSERT_EQ(PERSISTENCE_OK, told4);
    EXPECT_EQ(2, where);

    // Action
    const int sought2 = FilePersistenceElement::seekOutput(bos, 0);

    // Assert
    EXPECT_EQ(PERSISTENCE_NOT_SEEKABLE, sought2);
}

// Lines: '\r' dropped, an empty line is not the end, the last line may lack
// its '\n'

TEST(FilePersistenceElementTest, asciiLines)
{
    // 1. Arrange
    const char *text = "first\r\n\nlast";
    java::ByteArrayInputStream is(reinterpret_cast<const unsigned char *>(text), 12);
    java::String line;

    // Action
    const int lineRead1 = FilePersistenceElement::readAsciiLineChecked(is, &line);

    // Assert
    ASSERT_EQ(PERSISTENCE_OK, lineRead1);
    EXPECT_TRUE(line.equals("first"));

    // Action
    const int lineRead2 = FilePersistenceElement::readAsciiLineChecked(is, &line);

    // Assert
    ASSERT_EQ(PERSISTENCE_OK, lineRead2);
    EXPECT_TRUE(line.equals(""));

    // Action
    const int lineRead3 = FilePersistenceElement::readAsciiLineChecked(is, &line);

    // Assert
    ASSERT_EQ(PERSISTENCE_OK, lineRead3);
    EXPECT_TRUE(line.equals("last"));

    // Action
    const int lineRead4 = FilePersistenceElement::readAsciiLineChecked(is, &line);
    const int lineRead5 = FilePersistenceElement::readAsciiLineChecked(is, nullptr);

    // Assert
    EXPECT_EQ(PERSISTENCE_END_OF_STREAM, lineRead4);
    EXPECT_TRUE(line.equals("last"));
    EXPECT_EQ(PERSISTENCE_INVALID_ARGUMENT, lineRead5);
}

// Strings of fixed size: `size` bytes and one more that is skipped

TEST(FilePersistenceElementTest, asciiFixedSizeString)
{
    // 1. Arrange
    const unsigned char bytes[] = {'w', 'h', 'e', 'e', 'l', 0, 'a', 'b', 0, 0, 7, 42};
    java::ByteArrayInputStream is(bytes, 12);

    // Action
    char *text = FilePersistenceElement::readAsciiFixedSizeString(is, 5);

    // Assert
    ASSERT_NE(nullptr, text);
    EXPECT_STREQ("wheel", text);

    // Action
    std::free(text);
    const int available = is.available();
    // Padded with null characters
    text = FilePersistenceElement::readAsciiFixedSizeString(is, 4);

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

TEST(FilePersistenceElementTest, asciiFixedSizeStringWithoutSize)
{
    // 1. Arrange
    const unsigned char bytes[] = {1, 2};
    java::ByteArrayInputStream is(bytes, 2);

    // Action
    char *text = FilePersistenceElement::readAsciiFixedSizeString(is, 0);

    // Assert
    ASSERT_NE(nullptr, text);
    EXPECT_STREQ("", text);

    // Action
    std::free(text);
    text = FilePersistenceElement::readAsciiFixedSizeString(is, -1);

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

TEST(FilePersistenceElementTest, asciiFixedSizeStringAtTheEndOfTheStream)
{
    // 1. Arrange
    const unsigned char bytes[] = {'a', 'b', 'c'};
    java::ByteArrayInputStream is(bytes, 3);

    // Action
    char *text = FilePersistenceElement::readAsciiFixedSizeString(is, 6);

    // Assert
    ASSERT_NE(nullptr, text);
    EXPECT_EQ(0, std::memcmp("abc\0\0\0", text, 7));

    // Action
    std::free(text);
    const int readValue = is.read();

    // Assert
    EXPECT_EQ(-1, readValue);
}

// Numbers and texts written and read in their binary encodings, and the file
// system helpers

namespace {

// Access to the protected `extractExtensionFromFile`
class PersistenceElementFiles : public FilePersistenceElement {
  public:
    using FilePersistenceElement::extractExtensionFromFile;
};

// A new empty directory in $TMPDIR (or /tmp), removed with the files and
// the directories that the test leaves in it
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
            char command[600];
            std::snprintf(command, sizeof(command), "rm -rf '%s'", path);
            if ( std::system(command) != 0 ) {
                std::fprintf(stderr, "%s was not removed\n", path);
            }
        }
    }

    const char *name() const { return path; }

    std::string child(const char *name) const { return std::string(path) + "/" + name; }
};

std::vector<unsigned char> bytesOf(const java::ByteArrayOutputStream &os) {
    const unsigned char *data = os.toByteArray();
    return std::vector<unsigned char>(data, data + os.size());
}

// Takes the text returned by the readers, which is freed with free()
std::string taken(char *text) {
    std::string out(text);
    std::free(text);
    return out;
}

} // namespace

TEST(FilePersistenceElementTest, given_numbers_when_writingThemInBothByteOrders_then_haveTheirBytesAndAreReadBack)
{
    // 1. Arrange
    java::ByteArrayOutputStream os;

    // Action
    FilePersistenceElement::writeSignedShortLE(os, 0x1234);
    FilePersistenceElement::writeSignedShortBE(os, 0x1234);
    FilePersistenceElement::writeInt32LE(os, 0x12345678);
    FilePersistenceElement::writeLongBE(os, 0x01020304);
    FilePersistenceElement::writeFloatLE(os, 1.5F);
    FilePersistenceElement::writeFloatBE(os, -2.0F);
    FilePersistenceElement::writeInt64LE(os, 0x0102030405060708LL);
    FilePersistenceElement::writeDoubleLE(os, 0.1);
    FilePersistenceElement::writeBool(os, true);
    FilePersistenceElement::writeByte(os, 0x80);

    // Assert
    const std::vector<unsigned char> expected = {
        0x34, 0x12, 0x12, 0x34,
        0x78, 0x56, 0x34, 0x12, 0x01, 0x02, 0x03, 0x04,
        0x00, 0x00, 0xc0, 0x3f, 0xc0, 0x00, 0x00, 0x00,
        0x08, 0x07, 0x06, 0x05, 0x04, 0x03, 0x02, 0x01,
        0x9a, 0x99, 0x99, 0x99, 0x99, 0x99, 0xb9, 0x3f,
        0x01, 0x80};
    EXPECT_EQ(expected, bytesOf(os));

    // Action
    java::ByteArrayInputStream is(os.toByteArray(), os.size());

    // Assert
    EXPECT_EQ(0x1234, FilePersistenceElement::readSignedShortLE(is));
    EXPECT_EQ(0x1234, FilePersistenceElement::readSignedShortBE(is));
    EXPECT_EQ(0x12345678L, FilePersistenceElement::readLongLE(is));
    EXPECT_EQ(0x01020304L, FilePersistenceElement::readLongBE(is));
    EXPECT_EQ(1.5F, FilePersistenceElement::readFloatLE(is));
    EXPECT_EQ(-2.0F, FilePersistenceElement::readFloatBE(is));
    EXPECT_EQ(0x05060708L, FilePersistenceElement::readLongLE(is));
    EXPECT_EQ(0x01020304L, FilePersistenceElement::readLongLE(is));
    EXPECT_EQ(0.1, FilePersistenceElement::readDoubleLE(is));
    EXPECT_EQ(1, FilePersistenceElement::readByteUnsignedInt(is));
    EXPECT_EQ(-128, FilePersistenceElement::readByteInt(is));
}

TEST(FilePersistenceElementTest, given_bytesOfNumbers_when_convertingThem_then_giveTheNumbersInEachByteOrder)
{
    // 1. Arrange
    const unsigned char floatBE[] = {0x3f, 0x80, 0x00, 0x00};
    const unsigned char floatLE[] = {0x00, 0x00, 0x80, 0x3f};
    const unsigned char doubleBE[] = {0x3f, 0xf0, 0, 0, 0, 0, 0, 0};
    const unsigned char doubleLE[] = {0, 0, 0, 0, 0, 0, 0xf0, 0x3f};
    const unsigned char integers[] = {0x01, 0x02, 0x03, 0x04};
    unsigned char written[8] = {0};
    java::ByteArrayInputStream doubleStream(doubleBE, 8);

    // Action
    FilePersistenceElement::float2byteArrayBE(written, 0, 1.0F);
    FilePersistenceElement::float2byteArrayLE(written, 4, 1.0F);

    // Assert
    EXPECT_EQ(1.0F, FilePersistenceElement::byteArray2floatBE(floatBE, 0));
    EXPECT_EQ(1.0F, FilePersistenceElement::byteArray2floatLE(floatLE, 0));
    EXPECT_EQ(1.0, FilePersistenceElement::byteArray2doubleBE(doubleBE, 0));
    EXPECT_EQ(1.0, FilePersistenceElement::byteArray2doubleLE(doubleLE, 0));
    EXPECT_EQ(0x01020304L, FilePersistenceElement::byteArray2longBE(integers, 0));
    EXPECT_EQ(0x04030201L, FilePersistenceElement::byteArray2longLE(integers, 0));
    EXPECT_EQ(0x0203, FilePersistenceElement::byteArray2signedShortBE(integers, 1));
    EXPECT_EQ(0x0302, FilePersistenceElement::byteArray2signedShortLE(integers, 1));
    EXPECT_EQ(1.0, FilePersistenceElement::readDoubleBE(doubleStream));
    const unsigned char expected[] = {0x3f, 0x80, 0, 0, 0, 0, 0x80, 0x3f};
    EXPECT_EQ(0, std::memcmp(expected, written, 8));

    // Action
    FilePersistenceElement::signedShort2byteArrayBE(written, 0, 0x0102);
    FilePersistenceElement::signedShort2byteArrayLE(written, 2, 0x0102);

    // Assert
    const unsigned char shorts[] = {0x01, 0x02, 0x02, 0x01};
    EXPECT_EQ(0, std::memcmp(shorts, written, 4));
}

TEST(FilePersistenceElementTest, given_textLines_when_readingThem_then_dropTheirEndsAndKeepTheLastLineWithoutEnd)
{
    // 1. Arrange
    const unsigned char text[] = {'f', 'i', 'r', 's', 't', '\r', '\n', '\n',
                                  'l', 'a', 's', 't', ' ', 0xe9};
    java::ByteArrayInputStream is(text, 14);

    // Action
    const std::string first = taken(FilePersistenceElement::readAsciiLine(is));
    const std::string empty = taken(FilePersistenceElement::readAsciiLine(is));
    const std::string last = taken(FilePersistenceElement::readAsciiLine(is));

    // Assert
    EXPECT_EQ("first", first);
    EXPECT_EQ("", empty);
    EXPECT_EQ("last \xe9", last);
}

// Java throws EOFException

TEST(FilePersistenceElementTest, given_streamAtItsEnd_when_readingALine_then_givesAnEmptyLine)
{
    // 1. Arrange
    const unsigned char nothing[1] = {0};
    java::ByteArrayInputStream is(nothing, 0);

    // Action
    const std::string asciiLine = taken(FilePersistenceElement::readAsciiLine(is));
    const std::string utf8Line = taken(FilePersistenceElement::readUtf8Line(is));

    // Assert
    EXPECT_EQ("", asciiLine);
    EXPECT_EQ("", utf8Line);
}

TEST(FilePersistenceElementTest, given_writtenTexts_when_readingThem_then_haveTheirCharacters)
{
    // 1. Arrange
    java::ByteArrayOutputStream os;
    FilePersistenceElement::writeUtf8Line(os, "a\xc3\xb1o 5\xe2\x82\xac");
    FilePersistenceElement::writeUtf8String(os, "\xc3\xb1" "and\xc3\xba");
    FilePersistenceElement::writeAsciiString(os, "abc");
    FilePersistenceElement::writeAsciiLine(os, nullptr);
    FilePersistenceElement::writeUtf8Line(os, nullptr);
    const unsigned char last[] = {0xc3, 0xa9, 't', 0xc3, 0xa9};
    FilePersistenceElement::writeBytes(os, last, 5);
    java::ByteArrayInputStream is(os.toByteArray(), os.size());

    // Action
    const std::string utf8Line = taken(FilePersistenceElement::readUtf8Line(is));
    const std::string utf8String = taken(FilePersistenceElement::readUtf8String(is));
    const std::string asciiString = taken(FilePersistenceElement::readAsciiString(is));
    const std::string emptyAsciiLine = taken(FilePersistenceElement::readAsciiLine(is));
    const std::string emptyUtf8Line = taken(FilePersistenceElement::readUtf8Line(is));
    const std::string lastUtf8Line = taken(FilePersistenceElement::readUtf8Line(is));

    // Assert
    EXPECT_EQ("a\xc3\xb1o 5\xe2\x82\xac", utf8Line);
    EXPECT_EQ("\xc3\xb1" "and\xc3\xba", utf8String);
    EXPECT_EQ("abc", asciiString);
    EXPECT_EQ("", emptyAsciiLine);
    EXPECT_EQ("", emptyUtf8Line);
    EXPECT_EQ("\xc3\xa9t\xc3\xa9", lastUtf8Line);
}

// Java throws EOFException

TEST(FilePersistenceElementTest, given_stringWithoutItsNullCharacter_when_readingIt_then_readsUpToTheEnd)
{
    // 1. Arrange
    const unsigned char text[] = {'a', 'b', 'c'};
    java::ByteArrayInputStream asciiStream(text, 3);
    java::ByteArrayInputStream utf8Stream(text, 3);

    // Action
    const std::string ascii = taken(FilePersistenceElement::readAsciiString(asciiStream));
    const std::string utf8 = taken(FilePersistenceElement::readUtf8String(utf8Stream));

    // Assert
    EXPECT_EQ("abc", ascii);
    EXPECT_EQ("abc", utf8);
}

TEST(FilePersistenceElementTest, given_separatedTokens_when_readingThem_then_stopAtEachSeparatorNullCharacterAndEnd)
{
    // 1. Arrange
    const unsigned char text[] = {'a', 'b', ' ', 'c', ';', 0xe9, ',', ',', 'e', 0, 'f'};
    java::ByteArrayInputStream is(text, 11);
    const unsigned char separators[] = {' ', ',', ';'};

    // Action
    // The ';' is out of the first two separators
    const std::string first = taken(FilePersistenceElement::readAsciiToken(is, separators, 1));
    const std::string second = taken(FilePersistenceElement::readAsciiToken(is, separators, 2));
    const std::string empty = taken(FilePersistenceElement::readAsciiToken(is, separators, 2));
    const std::string beforeNull = taken(FilePersistenceElement::readAsciiToken(is, separators, 2));
    const std::string last = taken(FilePersistenceElement::readAsciiToken(is, separators, 2));

    // Assert
    EXPECT_EQ("ab", first);
    EXPECT_EQ("c;\xe9", second);
    EXPECT_EQ("", empty);
    EXPECT_EQ("e", beforeNull);
    EXPECT_EQ("f", last);
}

TEST(FilePersistenceElementTest, given_fileNames_when_extractingTheirExtensions_then_giveTheTextAfterTheirLastDot)
{
    // 1. Arrange
    const java::File archive("dir.d/scene.tar.gz");
    const java::File image("image.PNG");
    const java::File withoutDot("README");

    // Action
    const std::string archiveExtension = taken(PersistenceElementFiles::extractExtensionFromFile(archive));
    const std::string imageExtension = taken(PersistenceElementFiles::extractExtensionFromFile(image));
    const std::string withoutDotExtension = taken(PersistenceElementFiles::extractExtensionFromFile(withoutDot));

    // Assert
    EXPECT_EQ("gz", archiveExtension);
    EXPECT_EQ("PNG", imageExtension);
    EXPECT_EQ("README", withoutDotExtension);
}

TEST(FilePersistenceElementTest, given_directoryNames_when_checkingThem_then_createTheMissingOnesAndRejectFiles)
{
    // 1. Arrange
    TemporaryDirectory temporary;
    ASSERT_NE('\0', temporary.name()[0]);
    const std::string missing = temporary.child("a") + "/b";
    const std::string file = temporary.child("file");
    std::FILE *fd = std::fopen(file.c_str(), "w");
    ASSERT_NE(nullptr, fd);
    std::fputs("x", fd);
    std::fclose(fd);

    // Action
    const bool missingAccepted = FilePersistenceElement::checkDirectory(missing.c_str());
    const bool existingAccepted = FilePersistenceElement::checkDirectory(temporary.name());
    const bool fileAccepted = FilePersistenceElement::checkDirectory(file.c_str());
    const bool emptyAccepted = FilePersistenceElement::checkDirectory("");

    // Assert
    EXPECT_TRUE(missingAccepted);
    EXPECT_TRUE(java::File(missing.c_str()).isDirectory());
    EXPECT_TRUE(existingAccepted);
    EXPECT_FALSE(fileAccepted);
    EXPECT_FALSE(emptyAccepted);
}

TEST(FilePersistenceElementTest, given_libraryPath_when_verifyingLibraries_then_findOnlyTheFilesInIt)
{
    // 1. Arrange
    TemporaryDirectory temporary;
    ASSERT_NE('\0', temporary.name()[0]);
    const std::string directory = temporary.child("lib");
    ASSERT_TRUE(FilePersistenceElement::checkDirectory(directory.c_str()));
    std::FILE *fd = std::fopen((directory + "/libvtest.so").c_str(), "w");
    ASSERT_NE(nullptr, fd);
    std::fputs("x", fd);
    std::fclose(fd);
    const char *previous = std::getenv("JAVA_LIBRARY_PATH");
    const std::string saved = previous == nullptr ? "" : previous;
    const std::string paths = std::string(temporary.name()) + ":" + directory;
    setenv("JAVA_LIBRARY_PATH", paths.c_str(), 1);

    // Action
    const bool present = FilePersistenceElement::verifyLibrary("vtest");
    const bool missing = FilePersistenceElement::verifyLibrary("vmiss");
    if ( previous == nullptr ) {
        unsetenv("JAVA_LIBRARY_PATH");
    }
    else {
        setenv("JAVA_LIBRARY_PATH", saved.c_str(), 1);
    }

    // Assert
    EXPECT_TRUE(present);
    EXPECT_FALSE(missing);
}
