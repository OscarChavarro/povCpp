#ifndef __JAVA_DIGEST_EXCEPTION__
#define __JAVA_DIGEST_EXCEPTION__

#include "java/security/GeneralSecurityException.h"

namespace java {

/**
Emulation of `java.security.DigestException`: a message digest can not be
given, for example because the space for it is too short.
*/
class DigestException : public GeneralSecurityException {
  public:
    DigestException() : GeneralSecurityException() {}
    explicit DigestException(const String &message) : GeneralSecurityException(message) {}
    virtual ~DigestException() {}
};

}

#endif
