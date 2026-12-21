#ifndef __EXECUTION_EXCEPTION__
#define __EXECUTION_EXCEPTION__

#include "java/lang/Exception.h"
#include "java/lang/String.h"

namespace java {

/**
Emulation of `java.util.concurrent.ExecutionException`: a task threw an
exception.

Deviation from Java: there is no cause; the message is the one that it had.
*/
class ExecutionException : public Exception {
public:
    explicit ExecutionException(const java::String& msg) : Exception(msg) {}
};

}

#endif
