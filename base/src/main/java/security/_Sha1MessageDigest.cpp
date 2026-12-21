#include "java/security/DigestException.h"
#include "java/security/_Sha1MessageDigest.h"

namespace java {

static uint32_t
rotateLeft(uint32_t value, int distance)
{
    return (value << distance) | (value >> (32 - distance));
}

static void
putWord(unsigned char *bytes, uint32_t value)
{
    bytes[0] = (unsigned char)(value >> 24);
    bytes[1] = (unsigned char)(value >> 16);
    bytes[2] = (unsigned char)(value >> 8);
    bytes[3] = (unsigned char)value;
}

_Sha1MessageDigest::_Sha1MessageDigest(const String &algorithm) : MessageDigest(algorithm)
{
    engineReset();
}

_Sha1MessageDigest::~_Sha1MessageDigest()
{
}

int
_Sha1MessageDigest::engineGetDigestLength() const
{
    return DIGEST_LENGTH;
}

void
_Sha1MessageDigest::appendToBlock(unsigned char value)
{
    block[blockLength] = value;
    blockLength++;
    if ( blockLength == 64 ) {
        processBlock(block);
        blockLength = 0;
    }
}

void
_Sha1MessageDigest::processBlock(const unsigned char *bytes)
{
    int t;
    for ( t = 0; t < 16; t++ ) {
        schedule[t] = ((uint32_t)bytes[4 * t] << 24) | ((uint32_t)bytes[4 * t + 1] << 16) |
                      ((uint32_t)bytes[4 * t + 2] << 8) | (uint32_t)bytes[4 * t + 3];
    }
    for ( t = 16; t < 80; t++ ) {
        schedule[t] = rotateLeft(schedule[t - 3] ^ schedule[t - 8] ^ schedule[t - 14] ^ schedule[t - 16], 1);
    }

    uint32_t a = state[0];
    uint32_t b = state[1];
    uint32_t c = state[2];
    uint32_t d = state[3];
    uint32_t e = state[4];
    for ( t = 0; t < 80; t++ ) {
        uint32_t f;
        uint32_t k;
        if ( t < 20 ) {
            f = (b & c) | (~b & d);
            k = 0x5A827999UL;
        }
        else if ( t < 40 ) {
            f = b ^ c ^ d;
            k = 0x6ED9EBA1UL;
        }
        else if ( t < 60 ) {
            f = (b & c) | (b & d) | (c & d);
            k = 0x8F1BBCDCUL;
        }
        else {
            f = b ^ c ^ d;
            k = 0xCA62C1D6UL;
        }
        uint32_t temporary = rotateLeft(a, 5) + f + e + k + schedule[t];
        e = d;
        d = c;
        c = rotateLeft(b, 30);
        b = a;
        a = temporary;
    }
    state[0] += a;
    state[1] += b;
    state[2] += c;
    state[3] += d;
    state[4] += e;
}

void
_Sha1MessageDigest::engineUpdate(unsigned char input)
{
    engineUpdate(&input, 0, 1);
}

void
_Sha1MessageDigest::engineUpdate(const unsigned char *input, int offset, int length)
{
    uint32_t previousLow = byteCountLow;
    byteCountLow += (uint32_t)length;
    if ( byteCountLow < previousLow ) {
        byteCountHigh++;
    }

    int index = offset;
    int end = offset + length;
    while ( index < end ) {
        if ( blockLength == 0 && end - index >= 64 ) {
            processBlock(input + index);
            index += 64;
        }
        else {
            appendToBlock(input[index]);
            index++;
        }
    }
}

int
_Sha1MessageDigest::engineDigest(unsigned char *output, int offset, int length)
{
    if ( length < DIGEST_LENGTH ) {
        throw DigestException("Length must be at least 20 for SHA-1 digests");
    }

    uint32_t bitCountHigh = (byteCountHigh << 3) | (byteCountLow >> 29);
    uint32_t bitCountLow = byteCountLow << 3;
    appendToBlock(0x80);
    while ( blockLength != 56 ) {
        appendToBlock(0);
    }
    putWord(block + 56, bitCountHigh);
    putWord(block + 60, bitCountLow);
    processBlock(block);

    int i;
    for ( i = 0; i < 5; i++ ) {
        putWord(output + offset + 4 * i, state[i]);
    }
    engineReset();
    return DIGEST_LENGTH;
}

void
_Sha1MessageDigest::engineReset()
{
    state[0] = 0x67452301UL;
    state[1] = 0xEFCDAB89UL;
    state[2] = 0x98BADCFEUL;
    state[3] = 0x10325476UL;
    state[4] = 0xC3D2E1F0UL;
    blockLength = 0;
    byteCountLow = 0;
    byteCountHigh = 0;
}

}
