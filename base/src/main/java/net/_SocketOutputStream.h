#ifndef __JAVA_NET_SOCKET_OUTPUT_STREAM__
#define __JAVA_NET_SOCKET_OUTPUT_STREAM__

#include "java/io/OutputStream.h"
namespace java {
namespace net {

/**
The output stream of a `Socket` (internal to `Socket`, as the package-private
`java.net.SocketOutputStream` of the JDK).
*/
class _SocketOutputStream : public java::OutputStream {
    int fd_;
public:
    explicit _SocketOutputStream(int fd) : fd_(fd) {}
    void write(int value) override;
    void write(const unsigned char* buffer, int offset, int length) override;
    void flush() override {}
    void close() override;
};

} // net
} // java

#endif
