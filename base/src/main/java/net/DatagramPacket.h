#ifndef __DATAGRAM_PACKET__
#define __DATAGRAM_PACKET__

#include "java/net/InetAddress.h"
namespace java {
namespace net {

/**
Emulation of `java.net.DatagramPacket`: the data of a datagram that is sent or
received with a `DatagramSocket`, and the host and port at the other end.

As in Java, the packet refers to the buffer it is given: it does not copy nor
own it.

Deviations from Java: the length of the buffer is not known, so only negative
lengths and offsets are rejected, and the methods are not synchronized.
*/
class DatagramPacket final {
  private:
    unsigned char *buffer;
    int offset;
    // Length of the data, and the most that a reception may store
    int length;
    int bufferLength;
    InetAddress address;
    // False while the address is null in Java
    bool hasAddress;
    int port;

  public:
    /**
    A packet to receive datagrams of up to `length` bytes.
    @throws IllegalArgumentException if a length or offset is negative
    */
    DatagramPacket(unsigned char *buffer, int length);
    DatagramPacket(unsigned char *buffer, int offset, int length);

    /**
    A packet to send `length` bytes to a port of a host.
    @throws IllegalArgumentException if a length or offset is negative, or the
    port is not in 0..65535
    */
    DatagramPacket(unsigned char *buffer, int length, const InetAddress &address, int port);
    DatagramPacket(unsigned char *buffer, int offset, int length, const InetAddress &address, int port);

    /**
    @return the host that sent the received datagram, or the destination;
    nullptr if there is none.  It belongs to the packet
    */
    const InetAddress *getAddress() const { return hasAddress ? &address : nullptr; }
    int getPort() const { return port; }
    unsigned char *getData() const { return buffer; }
    int getOffset() const { return offset; }
    /// @return the length of the received data, or of the data to send
    int getLength() const { return length; }

    void setAddress(const InetAddress &address);
    void setPort(int port);
    void setData(unsigned char *buffer, int offset, int length);
    void setLength(int length);

    /**
    Internal to `DatagramSocket` (package-private in the JDK): the most that a
    reception may store, and the result of one, that does not change it.
    */
    int _getBufferLength() const { return bufferLength; }
    void _setReceived(int length, const InetAddress &address, int port);
};

} // net
} // java

#endif
