#ifndef __WIDGET_INTEGER_VARIABLE__
#define __WIDGET_INTEGER_VARIABLE__

#include "vsdk/toolkit/gui/widget/variable/WidgetVariable.h"

/**
A variable of type "Integer".
*/
class WidgetIntegerVariable : public WidgetVariable {
public:
    WidgetIntegerVariable() : WidgetVariable()
    {
        this->validRange = "(-INF, INF)";
    }
    virtual ~WidgetIntegerVariable() {}

    virtual java::String getType() const override
    {
        return "Integer";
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
