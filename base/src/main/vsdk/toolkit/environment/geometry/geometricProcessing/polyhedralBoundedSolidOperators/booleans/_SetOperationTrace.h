#ifndef ___SET_OPERATION_TRACE__
#define ___SET_OPERATION_TRACE__

#include "java/lang/String.h"

/**
Diagnostic trace of the boolean set-operation pipeline. It is off in normal
runs and is turned on with the system property
`vsdk.setop.tracePipelineSummary` (see `java::System::setProperty`).

C++ counterpart of Java's `_SetOperationTrace`.
*/
class _SetOperationTrace {
public:
    static bool isPipelineSummaryTraceEnabled();
    static void tracePipelineSummary(const java::String& message);

private:
    _SetOperationTrace() {}
};

#endif
