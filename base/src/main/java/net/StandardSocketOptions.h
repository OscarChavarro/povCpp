#ifndef __JAVA_STANDARD_SOCKET_OPTIONS__
#define __JAVA_STANDARD_SOCKET_OPTIONS__

#include "java/net/SocketOption.h"

namespace java {
namespace net {

/**
Emulation of `java.net.StandardSocketOptions`, the option that
`DatagramChannel` needs.

Deviation from Java: the name ends in `_OPTION`, since `SO_BROADCAST` is a
macro of the system.
*/
class StandardSocketOptions final {
  private:
    StandardSocketOptions();

  public:
    /// Datagrams may be sent to a broadcast address
    static const SocketOption<bool> SO_BROADCAST_OPTION;
};

} // net
} // java

#endif
