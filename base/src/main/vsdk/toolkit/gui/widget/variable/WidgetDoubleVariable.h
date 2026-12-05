#ifndef __WIDGET_DOUBLE_VARIABLE__
#define __WIDGET_DOUBLE_VARIABLE__

#include "vsdk/toolkit/gui/widget/variable/WidgetVariable.h"

/**
A variable of type "Double".
*/
class WidgetDoubleVariable : public WidgetVariable {
public:
    WidgetDoubleVariable() : WidgetVariable()
    {
        this->validRange = "(-INF, INF)";
    }
    virtual ~WidgetDoubleVariable() {}

    virtual java::String getType() const override
    {
        return "Double";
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
