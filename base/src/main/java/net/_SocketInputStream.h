#ifndef __JAVA_NET_SOCKET_INPUT_STREAM__
#define __JAVA_NET_SOCKET_INPUT_STREAM__

#include "java/io/InputStream.h"
namespace java {
namespace net {

/**
The input stream of a `Socket` (internal to `Socket`, as the package-private
`java.net.SocketInputStream` of the JDK).
*/
class _SocketInputStream : public java::InputStream {
    int fd_;
public:
    explicit _SocketInputStream(int fd) : fd_(fd) {}
    int read() override;
    int read(unsigned char* buffer, int offset, int length) override;
    void close() override;
};

} // net
} // java

#endif
