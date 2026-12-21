#include <cstring>

#include <netdb.h>
#include <netinet/in.h>
#include <sys/socket.h>

#include "java/net/InetAddress.h"
#include "java/net/UnknownHostException.h"
namespace java {
namespace net {

InetAddress::InetAddress(int a, int b, int c, int d)
{
    address[0] = static_cast<unsigned char>(a);
    address[1] = static_cast<unsigned char>(b);
    address[2] = static_cast<unsigned char>(c);
    address[3] = static_cast<unsigned char>(d);
}

InetAddress InetAddress::getByAddress(const unsigned char *address, int length)
{
    if ( length != 4 ) {
        throw UnknownHostException("addr is of illegal length");
    }
    return InetAddress(address[0], address[1], address[2], address[3]);
}

InetAddress InetAddress::getByName(const java::String &host)
{
    if ( host.isEmpty() ) {
        return getLoopbackAddress();
    }

    addrinfo hints;
    std::memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_DGRAM;

    addrinfo *result = nullptr;
    const int status = ::getaddrinfo(host.c_str(), nullptr, &hints, &result);
    if ( status != 0 ) {
        throw UnknownHostException(host + ": " + gai_strerror(status));
    }

    sockaddr_in found;
    std::memcpy(&found, result->ai_addr, sizeof(found));
    ::freeaddrinfo(result);
    return getByAddress(reinterpret_cast<const unsigned char *>(&found.sin_addr), 4);
}

InetAddress InetAddress::getLoopbackAddress()
{
    return InetAddress(127, 0, 0, 1);
}

java::String InetAddress::getHostAddress() const
{
    return java::String::format("%d.%d.%d.%d",
        static_cast<int>(address[0]), static_cast<int>(address[1]),
        static_cast<int>(address[2]), static_cast<int>(address[3]));
}

bool InetAddress::isSiteLocalAddress() const
{
    return address[0] == 10 ||
        (address[0] == 172 && (address[1] & 0xF0) == 16) ||
        (address[0] == 192 && address[1] == 168);
}

int InetAddress::hashCode() const
{
    const unsigned int value = (static_cast<unsigned int>(address[0]) << 24) |
        (static_cast<unsigned int>(address[1]) << 16) |
        (static_cast<unsigned int>(address[2]) << 8) | address[3];
    return static_cast<int>(value);
}

} // net
} // java
