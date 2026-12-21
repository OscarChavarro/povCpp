#ifndef __JAVA_NO_SUCH_ALGORITHM_EXCEPTION__
#define __JAVA_NO_SUCH_ALGORITHM_EXCEPTION__

#include "java/security/GeneralSecurityException.h"

namespace java {

/**
Emulation of `java.security.NoSuchAlgorithmException`: an algorithm is asked
for by a name that is not one of the available ones.
*/
class NoSuchAlgorithmException : public GeneralSecurityException {
  public:
    NoSuchAlgorithmException() : GeneralSecurityException() {}
    explicit NoSuchAlgorithmException(const String &message) : GeneralSecurityException(message) {}
    virtual ~NoSuchAlgorithmException() {}
};

}

#endif
