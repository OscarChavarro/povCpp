#ifndef __JAVA_UNKNOWN_HOST_EXCEPTION__
#define __JAVA_UNKNOWN_HOST_EXCEPTION__

#include "java/io/IOException.h"

namespace java {
namespace net {

/**
Emulation of `java.net.UnknownHostException`: the address of a host could not
be determined.
*/
class UnknownHostException : public java::IOException {
  public:
    UnknownHostException() : java::IOException() {}
    explicit UnknownHostException(const java::String &message) : java::IOException(message) {}
    virtual ~UnknownHostException() {}
};

} // net
} // java

#endif
