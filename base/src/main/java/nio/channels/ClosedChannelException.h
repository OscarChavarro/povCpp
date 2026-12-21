#ifndef __JAVA_CLOSED_CHANNEL_EXCEPTION__
#define __JAVA_CLOSED_CHANNEL_EXCEPTION__

#include "java/io/IOException.h"

namespace java {

/**
Emulation of `java.nio.channels.ClosedChannelException`: an operation is
tried on a closed channel.
*/
class ClosedChannelException : public IOException {
  public:
    ClosedChannelException() : IOException() {}
    virtual ~ClosedChannelException() {}
};

}

#endif
