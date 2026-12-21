#include "java/lang/IllegalArgumentException.h"
#include "java/lang/IndexOutOfBoundsException.h"
#include "java/security/MessageDigest.h"
#include "java/security/NoSuchAlgorithmException.h"
#include "java/security/_Sha1MessageDigest.h"

namespace java {

MessageDigest::MessageDigest(const String &algorithm) : algorithm(algorithm)
{
}

MessageDigest::~MessageDigest()
{
}

MessageDigest *
MessageDigest::getInstance(const String &algorithm)
{
    if ( algorithm.equalsIgnoreCase("SHA-1") || algorithm.equalsIgnoreCase("SHA1") ||
         algorithm.equalsIgnoreCase("SHA") ) {
        return new _Sha1MessageDigest(algorithm);
    }
    throw NoSuchAlgorithmException(algorithm + " MessageDigest not available");
}

String
MessageDigest::getAlgorithm() const
{
    return algorithm;
}

int
MessageDigest::getDigestLength() const
{
    return engineGetDigestLength();
}

void
MessageDigest::update(unsigned char input)
{
    engineUpdate(input);
}

void
MessageDigest::update(const unsigned char *input, int offset, int length)
{
    if ( input == nullptr ) {
        throw IllegalArgumentException("No input buffer given");
    }
    if ( offset < 0 || length < 0 ) {
        throw IndexOutOfBoundsException("offset or length is negative");
    }
    engineUpdate(input, offset, length);
}

int
MessageDigest::digest(unsigned char *output, int offset, int length)
{
    if ( output == nullptr ) {
        throw IllegalArgumentException("No output buffer given");
    }
    if ( offset < 0 || length < 0 ) {
        throw IllegalArgumentException("offset or len is less than 0");
    }
    return engineDigest(output, offset, length);
}

void
MessageDigest::reset()
{
    engineReset();
}

}
