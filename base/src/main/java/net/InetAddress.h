#ifndef __INET_ADDRESS__
#define __INET_ADDRESS__

#include "java/lang/String.h"
namespace java {
namespace net {

/**
Emulation of `java.net.InetAddress`: the IP address of a host.  As `String`,
it is immutable and it is used by value.

Deviation from Java: only IPv4 addresses (`java.net.Inet4Address`), and the
name of the host is not kept.
*/
class InetAddress {
  private:
    // In network byte order
    unsigned char address[4];

    InetAddress(int a, int b, int c, int d);

  public:
    /**
    @param address the bytes of the address, in network byte order
    @param length 4
    @throws UnknownHostException if the length is another one
    */
    static InetAddress getByAddress(const unsigned char *address, int length);

    /**
    @param host name of a host, or its address ("127.0.0.1"); as in Java, an
    empty one is the loopback address
    @return its first address
    @throws UnknownHostException if it has no address
    */
    static InetAddress getByName(const java::String &host);

    /// @return 127.0.0.1
    static InetAddress getLoopbackAddress();

    /**
    @return the 4 bytes of the address, in network byte order.  They belong to
    this object (Java gives a copy)
    */
    const unsigned char *getAddress() const { return address; }

    /// @return the address as text, "127.0.0.1"
    java::String getHostAddress() const;

    /// @return true for 0.0.0.0
    bool isAnyLocalAddress() const { return hashCode() == 0; }

    /// @return true for 127.x.x.x
    bool isLoopbackAddress() const { return address[0] == 127; }

    /**
    @return true for an address of a private network (RFC 1918): 10.x.x.x,
    172.16.x.x to 172.31.x.x and 192.168.x.x
    */
    bool isSiteLocalAddress() const;

    bool equals(const InetAddress &other) const { return hashCode() == other.hashCode(); }

    /// @return the address as an integer, as `java.net.Inet4Address`
    int hashCode() const;
};

} // net
} // java

#endif
