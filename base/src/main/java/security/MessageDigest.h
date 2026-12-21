#ifndef __JAVA_MESSAGE_DIGEST__
#define __JAVA_MESSAGE_DIGEST__

#include "java/lang/String.h"

namespace java {

/**
Emulation of `java.security.MessageDigest`: the hash of the bytes given to
`update`, made by the algorithm that `getInstance` names. As in Java,
`digest` gives the hash and resets the digest, so that it can be used again,
and each algorithm is a subclass that implements the `engine` methods (those
of Java's `MessageDigestSpi`).

Deviations from Java: the only algorithm is SHA-1 (named `SHA-1`, `SHA1` or
`SHA`, in any case, as in the JDK), without providers or `clone`;
`getInstance` gives a new digest that the caller owns; the bytes are
`unsigned char`, as in the rest of the port; and since a C++ array has no
length, a method that takes an array takes its range, and the hash is written
in an array of the caller by `digest(output, offset, length)` (there is no
`digest()` that gives a new array). A negative offset or length throws
`IndexOutOfBoundsException` (Java throws its subclass
`ArrayIndexOutOfBoundsException`).
*/
class MessageDigest {
  private:
    String algorithm;

    MessageDigest(const MessageDigest &other);
    MessageDigest &operator=(const MessageDigest &other);

  protected:
    explicit MessageDigest(const String &algorithm);

    virtual int
    engineGetDigestLength() const = 0;

    virtual void
    engineUpdate(unsigned char input) = 0;

    virtual void
    engineUpdate(const unsigned char *input, int offset, int length) = 0;

    /**
    Writes the hash and resets the digest.
    @return the number of bytes written
    @throws DigestException if `length` is shorter than the hash
    */
    virtual int
    engineDigest(unsigned char *output, int offset, int length) = 0;

    virtual void
    engineReset() = 0;

  public:
    /**
    @param algorithm the name of the algorithm
    @return a new digest, that the caller owns
    @throws NoSuchAlgorithmException if no algorithm has that name
    */
    static MessageDigest *
    getInstance(const String &algorithm);

    virtual ~MessageDigest();

    /**
    @return the name given to `getInstance`
    */
    String
    getAlgorithm() const;

    /**
    @return the length of the hash, in bytes
    */
    int
    getDigestLength() const;

    void
    update(unsigned char input);

    /**
    Adds the bytes from `offset` to `offset + length - 1` of `input`.
    @throws IllegalArgumentException if `input` is null
    @throws IndexOutOfBoundsException if `offset` or `length` is negative
    */
    void
    update(const unsigned char *input, int offset, int length);

    /**
    Writes the hash of the bytes given since the last reset in `output`, from
    `offset`, and resets the digest.
    @param length the space for the hash in `output`
    @return the length of the hash
    @throws IllegalArgumentException if `output` is null, or `offset` or
    `length` is negative
    @throws DigestException if `length` is shorter than the hash
    */
    int
    digest(unsigned char *output, int offset, int length);

    /**
    Discards the bytes given since the last reset.
    */
    void
    reset();
};

}

#endif
