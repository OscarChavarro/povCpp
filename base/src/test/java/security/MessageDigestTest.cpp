#include <gtest/gtest.h>
#include "java/lang/IllegalArgumentException.h"
#include "java/lang/IndexOutOfBoundsException.h"
#include "java/security/DigestException.h"
#include "java/security/MessageDigest.h"
#include "java/security/NoSuchAlgorithmException.h"

/*
Contract tests for `MessageDigest`, the C++ emulation of
`java.security.MessageDigest` with SHA-1: the hashes of the test vectors of
FIPS 180-4 and of the lengths where the padding takes another block, the same
hash for a message given at once or in pieces, the reset of `digest` and
`reset`, the names of the algorithm, and the checks of the arguments.
*/

/** The hash of `message` as lowercase hexadecimal text, in `text`. */
static void
hashText(java::MessageDigest &digest, const unsigned char *message, int length, char *text)
{
    static const char DIGITS[] = "0123456789abcdef";
    unsigned char hash[20];
    digest.update(message, 0, length);
    digest.digest(hash, 0, 20);
    int i;
    for ( i = 0; i < 20; i++ ) {
        text[2 * i] = DIGITS[hash[i] >> 4];
        text[2 * i + 1] = DIGITS[hash[i] & 0x0F];
    }
    text[40] = '\0';
}

TEST(MessageDigestTest, givenTheVectorsOfFips180_whenDigested_thenTheHashesAreTheKnownOnes)
{
    // 1. Arrange
    java::MessageDigest *digest = java::MessageDigest::getInstance("SHA-1");
    const char *abc = "abc";
    const char *twoBlocks = "abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq";
    char text[41];

    // Action and Assert
    hashText(*digest, (const unsigned char *)"", 0, text);
    EXPECT_STREQ("da39a3ee5e6b4b0d3255bfef95601890afd80709", text);
    hashText(*digest, (const unsigned char *)abc, 3, text);
    EXPECT_STREQ("a9993e364706816aba3e25717850c26c9cd0d89d", text);
    hashText(*digest, (const unsigned char *)twoBlocks, 56, text);
    EXPECT_STREQ("84983e441c3bd26ebaae4aa1f95129e5e54670f1", text);
    delete digest;
}

TEST(MessageDigestTest, givenAMillionBytes_whenGivenInPieces_thenTheHashIsTheKnownOne)
{
    // 1. Arrange
    java::MessageDigest *digest = java::MessageDigest::getInstance("SHA-1");
    static unsigned char piece[1000];
    int i;
    for ( i = 0; i < 1000; i++ ) {
        piece[i] = 'a';
    }
    char text[41];

    // Action
    for ( i = 0; i < 999; i++ ) {
        digest->update(piece, 0, 1000);
    }
    hashText(*digest, piece, 1000, text);

    // Assert
    EXPECT_STREQ("34aa973cd4c4daa4f61eeb2bdbad27316534016f", text);
    delete digest;
}

TEST(MessageDigestTest, givenTheLengthsAroundAPaddedBlock_whenDigested_thenTheHashesAreTheKnownOnes)
{
    // 1. Arrange
    java::MessageDigest *digest = java::MessageDigest::getInstance("SHA-1");
    unsigned char message[120];
    int i;
    for ( i = 0; i < 120; i++ ) {
        message[i] = (unsigned char)i;
    }
    char text[41];

    // Action and Assert
    hashText(*digest, message, 55, text);
    EXPECT_STREQ("8ae2d46729cfe68ff927af5eec9c7d1b66d65ac2", text);
    hashText(*digest, message, 56, text);
    EXPECT_STREQ("636e2ec698dac903498e648bd2f3af641d3c88cb", text);
    hashText(*digest, message, 63, text);
    EXPECT_STREQ("6d942da0c4392b123528f2905c713a3ce28364bd", text);
    hashText(*digest, message, 64, text);
    EXPECT_STREQ("c6138d514ffa2135bfce0ed0b8fac65669917ec7", text);
    hashText(*digest, message, 65, text);
    EXPECT_STREQ("69bd728ad6e13cd76ff19751fde427b00e395746", text);
    hashText(*digest, message, 119, text);
    EXPECT_STREQ("41c89d06001bab4ab78736b44efe7ce18ce6ae08", text);
    hashText(*digest, message, 120, text);
    EXPECT_STREQ("d3dbd653bd8597b7475321b60a36891278e6a04a", text);
    delete digest;
}

TEST(MessageDigestTest, givenAMessageInPieces_whenDigested_thenTheHashIsTheOneOfTheWholeMessage)
{
    // 1. Arrange
    java::MessageDigest *digest = java::MessageDigest::getInstance("SHA-1");
    const unsigned char *message = (const unsigned char *)"The quick brown fox jumps over the lazy dog";
    char text[41];

    // Action
    digest->update(message, 0, 3);
    digest->update(message[3]);
    digest->update(message, 4, 0);
    digest->update(message, 4, 30);
    hashText(*digest, message + 34, 9, text);

    // Assert
    EXPECT_STREQ("2fd4e1c67a2d28fced849ee1bb76e7391b93eb12", text);
    delete digest;
}

TEST(MessageDigestTest, givenBytesGiven_whenReset_thenTheyAreDiscarded)
{
    // 1. Arrange
    java::MessageDigest *digest = java::MessageDigest::getInstance("SHA-1");
    char text[41];
    digest->update((const unsigned char *)"discarded", 0, 9);

    // Action
    digest->reset();
    hashText(*digest, (const unsigned char *)"abc", 3, text);

    // Assert
    EXPECT_STREQ("a9993e364706816aba3e25717850c26c9cd0d89d", text);
    delete digest;
}

TEST(MessageDigestTest, givenTheNamesOfTheJdk_whenAskedFor_thenTheyGiveSha1)
{
    // 1. Arrange
    const char *names[] = {"SHA-1", "sha-1", "SHA1", "sha"};
    int i;

    for ( i = 0; i < 4; i++ ) {
        // Action
        java::MessageDigest *digest = java::MessageDigest::getInstance(names[i]);

        // Assert
        EXPECT_STREQ(names[i], digest->getAlgorithm().c_str());
        EXPECT_EQ(20, digest->getDigestLength());
        delete digest;
    }
    EXPECT_THROW(java::MessageDigest::getInstance("MD5"), java::NoSuchAlgorithmException);
    EXPECT_THROW(java::MessageDigest::getInstance("SHA-2"), java::NoSuchAlgorithmException);
}

TEST(MessageDigestTest, givenWrongArguments_whenUsed_thenTheyAreRejected)
{
    // 1. Arrange
    java::MessageDigest *digest = java::MessageDigest::getInstance("SHA-1");
    unsigned char bytes[24];
    int i;
    for ( i = 0; i < 24; i++ ) {
        bytes[i] = 0;
    }

    // Action and Assert
    EXPECT_THROW(digest->update(nullptr, 0, 0), java::IllegalArgumentException);
    EXPECT_THROW(digest->update(bytes, -1, 1), java::IndexOutOfBoundsException);
    EXPECT_THROW(digest->update(bytes, 0, -1), java::IndexOutOfBoundsException);
    EXPECT_THROW(digest->digest(nullptr, 0, 20), java::IllegalArgumentException);
    EXPECT_THROW(digest->digest(bytes, -1, 20), java::IllegalArgumentException);
    EXPECT_THROW(digest->digest(bytes, 0, 19), java::DigestException);
    EXPECT_EQ(20, digest->digest(bytes, 4, 20));
    EXPECT_EQ(0xda, bytes[4]);
    EXPECT_EQ(0x09, bytes[23]);
    delete digest;
}
