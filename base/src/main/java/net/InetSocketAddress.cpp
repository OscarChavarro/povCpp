#include "java/lang/IllegalArgumentException.h"
#include "java/net/InetSocketAddress.h"
namespace java {
namespace net {

namespace {

const unsigned char WILDCARD[] = {0, 0, 0, 0};

}

InetSocketAddress::InetSocketAddress(int port) : InetSocketAddress(InetAddress::getByAddress(WILDCARD, 4), port)
{
}

InetSocketAddress::InetSocketAddress(const InetAddress &address, int port) : address(address), port(port)
{
    if ( port < 0 || port > 0xFFFF ) {
        throw java::IllegalArgumentException(java::String::format("port out of range:%d", port));
    }
}

bool InetSocketAddress::equals(const InetSocketAddress &other) const
{
    return port == other.port && address.equals(other.address);
}

} // net
} // java
