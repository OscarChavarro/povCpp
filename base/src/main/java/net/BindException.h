#ifndef __JAVA_BIND_EXCEPTION__
#define __JAVA_BIND_EXCEPTION__

#include "java/net/SocketException.h"

namespace java {
namespace net {

/**
Emulation of `java.net.BindException`: a socket can not use the requested
local port, for example because another socket has it.
*/
class BindException : public SocketException {
  public:
    BindException() : SocketException() {}
    explicit BindException(const java::String &message) : SocketException(message) {}
    virtual ~BindException() {}
};

} // net
} // java

#endif
