#ifndef __JAVA_BUFFER_UNDERFLOW_EXCEPTION__
#define __JAVA_BUFFER_UNDERFLOW_EXCEPTION__

#include "java/lang/RuntimeException.h"

namespace java {

/**
Emulation of `java.nio.BufferUnderflowException`: a relative get operation
reaches the limit of its buffer.
*/
class BufferUnderflowException : public RuntimeException {
  public:
    BufferUnderflowException() : RuntimeException() {}
    virtual ~BufferUnderflowException() {}
};

}

#endif
