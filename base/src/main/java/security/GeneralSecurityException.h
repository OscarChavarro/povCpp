#ifndef __JAVA_GENERAL_SECURITY_EXCEPTION__
#define __JAVA_GENERAL_SECURITY_EXCEPTION__

#include "java/lang/Exception.h"

namespace java {

/**
Emulation of `java.security.GeneralSecurityException`: the parent of the
exceptions of the security classes.
*/
class GeneralSecurityException : public Exception {
  public:
    GeneralSecurityException() : Exception() {}
    explicit GeneralSecurityException(const String &message) : Exception(message) {}
    virtual ~GeneralSecurityException() {}
};

}

#endif
