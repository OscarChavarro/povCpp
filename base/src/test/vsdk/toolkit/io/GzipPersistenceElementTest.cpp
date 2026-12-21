#include <cstdio>
#include <string>
#include <gtest/gtest.h>
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/GzipPersistenceElement.h"

/**
`GzipPersistenceElement` over `etc/geometry/vrml/earth.wrl.gz`, made by `gzip`
from `etc/geometry/vrml/earth.wrl`. C++ only: Java and TypeScript read gzip with
their platforms' classes.
*/
namespace {

std::string fileBytes(const char* path)
{
    std::string bytes;
    FILE* in = std::fopen(path, "rb");
    if ( in == nullptr ) {
        return bytes;
    }
    int c;
    while ( (c = std::fgetc(in)) != EOF ) {
        bytes.push_back(static_cast<char>(c));
    }
    std::fclose(in);
    return bytes;
}

/// The bytes are not copied: they must live as long as the element
PersistenceElement* elementOf(const std::string& bytes)
{
    return FilePersistenceElement::ofBytes(
        reinterpret_cast<const unsigned char*>(bytes.data()), static_cast<int>(bytes.size()));
}

/// Every byte the element gives, up to its end
std::string readAll(PersistenceElement* element)
{
    std::string bytes;
    int value = 0;
    while ( element->readUInt8(&value) == PERSISTENCE_OK ) {
        bytes.push_back(static_cast<char>(value));
    }
    return bytes;
}

const char* const PLAIN = VITRAL_REPOSITORY_ROOT "/etc/geometry/vrml/earth.wrl";
const char* const COMPRESSED = VITRAL_REPOSITORY_ROOT "/etc/geometry/vrml/earth.wrl.gz";

} // namespace

TEST(GzipPersistenceElementTest, given_elements_when_checkingTheMagicNumber_then_findsGzipAndKeepsThePosition)
{
    // 1. Arrange
    std::string compressed = fileBytes(COMPRESSED);
    std::string plain = fileBytes(PLAIN);
    ASSERT_GT(compressed.size(), 2u);
    PersistenceElement* gzip = elementOf(compressed);
    PersistenceElement* text = elementOf(plain);

    // Action and assert
    EXPECT_TRUE(GzipPersistenceElement::startsWithGzipMagic(gzip));
    EXPECT_FALSE(GzipPersistenceElement::startsWithGzipMagic(text));
    long position = -1;
    ASSERT_EQ(gzip->position(&position), PERSISTENCE_OK);
    EXPECT_EQ(position, 0);
    int first = 0;
    ASSERT_EQ(gzip->readUInt8(&first), PERSISTENCE_OK);
    EXPECT_EQ(first, 0x1f);
    EXPECT_FALSE(GzipPersistenceElement::startsWithGzipMagic(nullptr));
    delete gzip;
    delete text;
}

#ifdef VITRAL_WITH_ZLIB

TEST(GzipPersistenceElementTest, given_gzipFile_when_reading_then_givesTheBytesOfTheOriginal)
{
    // 1. Arrange
    std::string compressed = fileBytes(COMPRESSED);
    std::string plain = fileBytes(PLAIN);
    ASSERT_FALSE(plain.empty());
    GzipPersistenceElement* element = GzipPersistenceElement::of(elementOf(compressed));
    ASSERT_NE(element, nullptr);

    // Action
    std::string inflated = readAll(element);

    // Assert
    EXPECT_TRUE(GzipPersistenceElement::isAvailable());
    EXPECT_EQ(inflated, plain);
    EXPECT_TRUE(element->getProblem().isEmpty());
    EXPECT_FALSE(element->isSeekable());
    delete element;
}

TEST(GzipPersistenceElementTest, given_twoGzipMembers_when_reading_then_givesBothOneAfterTheOther)
{
    // 1. Arrange: RFC 1952, 2.2: a gzip file is a series of members
    std::string compressed = fileBytes(COMPRESSED);
    std::string plain = fileBytes(PLAIN);
    std::string twice = compressed + compressed;
    GzipPersistenceElement* element = GzipPersistenceElement::of(elementOf(twice));

    // Action
    std::string inflated = readAll(element);

    // Assert
    EXPECT_EQ(inflated, plain + plain);
    EXPECT_TRUE(element->getProblem().isEmpty());
    delete element;
}

TEST(GzipPersistenceElementTest, given_zeroPaddingAfterTheLastMember_when_reading_then_ignoresIt)
{
    // 1. Arrange: as Java's GZIPInputStream, bytes after the last member
    // that do not start another one are not data
    std::string compressed = fileBytes(COMPRESSED);
    std::string plain = fileBytes(PLAIN);
    std::string padded = compressed + std::string(16, '\0');
    GzipPersistenceElement* element = GzipPersistenceElement::of(elementOf(padded));

    // Action
    std::string inflated = readAll(element);

    // Assert
    EXPECT_EQ(inflated, plain);
    EXPECT_TRUE(element->getProblem().isEmpty());
    delete element;
}

TEST(GzipPersistenceElementTest, given_truncatedGzipFile_when_reading_then_endsAndTellsTheProblem)
{
    // 1. Arrange
    std::string compressed = fileBytes(COMPRESSED);
    std::string plain = fileBytes(PLAIN);
    std::string half = compressed.substr(0, compressed.size() / 2);
    GzipPersistenceElement* element = GzipPersistenceElement::of(elementOf(half));

    // Action
    std::string inflated = readAll(element);

    // Assert
    EXPECT_LT(inflated.size(), plain.size());
    EXPECT_EQ(inflated, plain.substr(0, inflated.size()));
    EXPECT_FALSE(element->getProblem().isEmpty());
    delete element;
}

TEST(GzipPersistenceElementTest, given_corruptGzipFile_when_reading_then_endsAndTellsTheProblem)
{
    // 1. Arrange: a changed byte of the deflated data breaks its codes or
    // its CRC-32
    std::string compressed = fileBytes(COMPRESSED);
    compressed[compressed.size() / 2] = static_cast<char>(compressed[compressed.size() / 2] ^ 0x5a);
    GzipPersistenceElement* element = GzipPersistenceElement::of(elementOf(compressed));

    // Action
    readAll(element);

    // Assert
    EXPECT_FALSE(element->getProblem().isEmpty());
    delete element;
}

#else

TEST(GzipPersistenceElementTest, given_buildWithoutZlib_when_decorating_then_givesNothing)
{
    // 1. Arrange
    std::string compressed = fileBytes(COMPRESSED);

    // Action and assert
    EXPECT_FALSE(GzipPersistenceElement::isAvailable());
    EXPECT_EQ(GzipPersistenceElement::of(elementOf(compressed)), nullptr);
}

#endif
