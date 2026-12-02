#ifndef __SOCKET__
#define __SOCKET__

#include "java/lang/String.h"
#include "java/net/_SocketInputStream.h"
#include "java/net/_SocketOutputStream.h"
namespace java {
namespace net {

/**
Emulation of `java.net.Socket`: a TCP connection.
*/
class Socket {
    int fd_;
    _SocketInputStream  in_;
    _SocketOutputStream out_;

    static int connectToHost(const java::String& host, int port);

    Socket(const Socket&);
    Socket& operator=(const Socket&);

protected:
    /**
    A socket over a connected file descriptor, as the sockets that
    `ServerSocket.accept` returns (Java builds them from a `SocketImpl`).
    */
    explicit Socket(int fd) : fd_(fd), in_(fd), out_(fd) {}

public:
    Socket(const java::String& host, int port);
    virtual ~Socket() { close(); }
    java::InputStream*  getInputStream()  { return &in_;  }
    java::OutputStream* getOutputStream() { return &out_; }
    bool isConnected() const { return fd_ >= 0; }
    bool isClosed() const { return fd_ < 0; }
    void close();
};

} // net
} // java

#endif
