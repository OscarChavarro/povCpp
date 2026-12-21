#ifndef __JAVA_SHA1_MESSAGE_DIGEST__
#define __JAVA_SHA1_MESSAGE_DIGEST__

#include <cstdint>

#include "java/security/MessageDigest.h"

namespace java {

/**
The SHA-1 of FIPS 180-4, a hash of 160 bits (internal to `MessageDigest`, as
`sun.security.provider.SHA` of the JDK): the message, padded to a whole
number of blocks of 64 bytes, changes the five words of the hash one block at
a time.
*/
class _Sha1MessageDigest : public MessageDigest {
  private:
    // The five words of the hash of the blocks processed
    uint32_t state[5];
    // The bytes of the block that is not complete yet
    unsigned char block[64];
    int blockLength;
    // The number of bytes given since the last reset, in two words
    uint32_t byteCountLow;
    uint32_t byteCountHigh;
    // The message schedule of the block that is processed
    uint32_t schedule[80];

    void
    appendToBlock(unsigned char value);

    void
    processBlock(const unsigned char *bytes);

  protected:
    int
    engineGetDigestLength() const override;

    void
    engineUpdate(unsigned char input) override;

    void
    engineUpdate(const unsigned char *input, int offset, int length) override;

    int
    engineDigest(unsigned char *output, int offset, int length) override;

    void
    engineReset() override;

  public:
    static const int DIGEST_LENGTH = 20;

    explicit _Sha1MessageDigest(const String &algorithm);
    virtual ~_Sha1MessageDigest();
};

}

#endif
