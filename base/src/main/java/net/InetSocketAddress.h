#ifndef __JAVA_INET_SOCKET_ADDRESS__
#define __JAVA_INET_SOCKET_ADDRESS__

#include "java/net/InetAddress.h"

namespace java {
namespace net {

/**
Emulation of `java.net.InetSocketAddress`: a port of a host.  As
`InetAddress`, it is immutable and it is used by value.

Deviation from Java: the host is always an IP address (the names are resolved
with `InetAddress::getByName`), so no address is unresolved, and there is no
`SocketAddress`, since it is the only type of address.
*/
class InetSocketAddress final {
  private:
    InetAddress address;
    int port;

  public:
    /**
    A port of the wildcard address, 0.0.0.0.
    @param port 0 for any free one
    @throws IllegalArgumentException if the port is not in 0..65535
    */
    explicit InetSocketAddress(int port);

    /// @throws IllegalArgumentException if the port is not in 0..65535
    InetSocketAddress(const InetAddress &address, int port);

    const InetAddress &getAddress() const { return address; }
    int getPort() const { return port; }

    bool equals(const InetSocketAddress &other) const;
};

} // net
} // java

#endif
