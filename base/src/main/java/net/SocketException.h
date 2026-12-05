#ifndef __JAVA_SOCKET_EXCEPTION__
#define __JAVA_SOCKET_EXCEPTION__

#include "java/io/IOException.h"

namespace java {
namespace net {

/**
Emulation of `java.net.SocketException`: an error creating or using a socket,
for example one that is closed.
*/
class SocketException : public java::IOException {
  public:
    SocketException() : java::IOException() {}
    explicit SocketException(const java::String &message) : java::IOException(message) {}
    virtual ~SocketException() {}
};

} // net
} // java

#endif
