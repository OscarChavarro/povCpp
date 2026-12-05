#include "java/lang/IllegalArgumentException.h"
#include "java/net/DatagramPacket.h"
namespace java {
namespace net {

DatagramPacket::DatagramPacket(unsigned char *buffer, int length) : DatagramPacket(buffer, 0, length)
{
}

DatagramPacket::DatagramPacket(unsigned char *buffer, int offset, int length)
    : buffer(nullptr), offset(0), length(0), bufferLength(0), address(InetAddress::getLoopbackAddress()), hasAddress(false), port(0)
{
    setData(buffer, offset, length);
}

DatagramPacket::DatagramPacket(unsigned char *buffer, int length, const InetAddress &address, int port)
    : DatagramPacket(buffer, 0, length, address, port)
{
}

DatagramPacket::DatagramPacket(unsigned char *buffer, int offset, int length, const InetAddress &address, int port)
    : DatagramPacket(buffer, offset, length)
{
    setAddress(address);
    setPort(port);
}

void DatagramPacket::setAddress(const InetAddress &address)
{
    this->address = address;
    hasAddress = true;
}

void DatagramPacket::setPort(int port)
{
    if ( port < 0 || port > 0xFFFF ) {
        throw java::IllegalArgumentException(java::String::format("Port out of range:%d", port));
    }
    this->port = port;
}

void DatagramPacket::setData(unsigned char *buffer, int offset, int length)
{
    if ( offset < 0 || length < 0 || (buffer == nullptr && length > 0) ) {
        throw java::IllegalArgumentException("illegal length or offset");
    }
    this->buffer = buffer;
    this->offset = offset;
    this->length = length;
    bufferLength = length;
}

void DatagramPacket::setLength(int length)
{
    if ( length < 0 ) {
        throw java::IllegalArgumentException("illegal length");
    }
    this->length = length;
    bufferLength = length;
}

void DatagramPacket::_setReceived(int length, const InetAddress &address, int port)
{
    this->length = length;
    this->address = address;
    hasAddress = true;
    this->port = port;
}

} // net
} // java
