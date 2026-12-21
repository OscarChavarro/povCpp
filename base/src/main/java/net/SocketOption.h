#ifndef __JAVA_SOCKET_OPTION__
#define __JAVA_SOCKET_OPTION__

#include "java/lang/String.h"

namespace java {
namespace net {

/**
Emulation of `java.net.SocketOption`: an option of a socket, whose value is of
type T.  As in Java, the standard ones are the constants of
`StandardSocketOptions`, and an option is only equal to itself.
*/
template <class T>
class SocketOption {
  private:
    const char *text;

    SocketOption(const SocketOption &other);
    SocketOption &operator=(const SocketOption &other);

  public:
    constexpr explicit SocketOption(const char *name) : text(name) {}

    java::String name() const { return text; }
};

} // net
} // java

#endif
