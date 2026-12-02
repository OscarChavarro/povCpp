#ifndef __SERVER_SOCKET__
#define __SERVER_SOCKET__

#include "java/net/Socket.h"
namespace java {
namespace net {

// Mirrors java.net.ServerSocket: binds a port, accepts client connections.
class ServerSocket {
    int listenFd_;
    int port_;

    ServerSocket(const ServerSocket&);
    ServerSocket& operator=(const ServerSocket&);
public:
    explicit ServerSocket(int port);
    ~ServerSocket() { close(); }

    // Blocks until a client connects. Caller owns the returned Socket*.
    Socket* accept();
    void close();
    /**
    @return true when the socket is closed, or when it could not be bound
    (Java throws an `IOException` from the constructor)
    */
    bool isClosed() const { return listenFd_ < 0; }
    bool isBound() const { return listenFd_ >= 0; }
    /**
    @return the port given to the constructor, or -1 if it is not bound
    */
    int getLocalPort() const { return listenFd_ >= 0 ? port_ : -1; }
};

} // net
} // java

#endif
