#ifndef __WIDGET_STRING_VARIABLE__
#define __WIDGET_STRING_VARIABLE__

#include "vsdk/toolkit/gui/widget/variable/WidgetVariable.h"

/**
A variable of type "String".
*/
class WidgetStringVariable : public WidgetVariable {
public:
    WidgetStringVariable() : WidgetVariable() {}
    virtual ~WidgetStringVariable() {}

    virtual java::String getType() const override
    {
        return "String";
    }

    virtual java::String getValidRange() const override
    {
        return validRange;
    }

    virtual void setValidRange(const java::String& vr) override
    {
        validRange = vr;
    }
};

#endif
