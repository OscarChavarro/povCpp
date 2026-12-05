#ifndef __DATAGRAM_SOCKET__
#define __DATAGRAM_SOCKET__

#include "java/io/Closeable.h"
#include "java/net/DatagramPacket.h"
#include "java/util/concurrent/locks/ReentrantLock.h"
namespace java {
namespace net {

/**
Emulation of `java.net.DatagramSocket`: sends and receives UDP datagrams
through a local port.  As in Java, it can be used from several threads (for
example, one blocked in `receive` while others call `send`), it may send to the
broadcast address, and `close` ends the operations in progress.

Deviation from Java: IPv4 only.
*/
class DatagramSocket : public java::Closeable {
  private:
    int fd;
    // Written by close, to end the receptions in progress
    int wakeUpPipe[2];
    java::ReentrantLock lock;
    java::Condition *unused;
    // Threads that are inside of send or receive
    int users;
    bool closed;

    DatagramSocket(const DatagramSocket &other);
    DatagramSocket &operator=(const DatagramSocket &other);

    void open(int port);
    void closeDescriptors();
    void beginUse();
    void endUse();

  public:
    /**
    Binds the socket to any free local port.
    @throws SocketException if the socket can not be created
    */
    DatagramSocket();

    /**
    @param port local port, 0 for any free one
    @throws BindException if the port can not be used
    @throws SocketException if the socket can not be created
    @throws IllegalArgumentException if the port is not in 0..65535
    */
    explicit DatagramSocket(int port);

    virtual ~DatagramSocket();

    /**
    @throws IllegalArgumentException if the packet has no address
    @throws SocketException if the socket is closed or the packet can not be
    sent
    */
    void send(const DatagramPacket &packet);

    /**
    Blocks until a datagram arrives, and stores its data, length and sender in
    the packet.  What does not fit in the packet is lost.
    @throws SocketException if the socket is closed, also while it waits
    */
    void receive(DatagramPacket &packet);

    /// @return the port of the socket, or -1 if it is closed
    int getLocalPort();

    bool isClosed();

    void close() override;
};

} // net
} // java

#endif
