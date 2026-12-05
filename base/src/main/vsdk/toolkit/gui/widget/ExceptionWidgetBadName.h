#ifndef __EXCEPTION_WIDGET_BAD_NAME__
#define __EXCEPTION_WIDGET_BAD_NAME__

#include "java/lang/String.h"
#include "vsdk/toolkit/common/VSDKException.h"

/**
Thrown when a part of a GUI definition lacks its required name (or id).

C++ port note: it derives from `VSDKException` (a `java::Exception`), and
its message is the text of the Java `toString`.
*/
class ExceptionWidgetBadName : public VSDKException {
public:
    ExceptionWidgetBadName() : VSDKException("Bad name") {}
    virtual ~ExceptionWidgetBadName() {}

    java::String toString() const
    {
        return "Bad name";
    }
};

#endif
