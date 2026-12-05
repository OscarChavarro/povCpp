#ifndef __WIDGET_COLOR_RGB_VARIABLE__
#define __WIDGET_COLOR_RGB_VARIABLE__

#include "vsdk/toolkit/gui/widget/variable/WidgetVariable.h"

/**
A variable of type "ColorRgb".
*/
class WidgetColorRgbVariable : public WidgetVariable {
public:
    WidgetColorRgbVariable() : WidgetVariable()
    {
        this->validRange = "<[0.0, 1.0], [0.0, 1.0], [0.0, 1.0]>";
    }
    virtual ~WidgetColorRgbVariable() {}

    virtual java::String getType() const override
    {
        return "ColorRgb";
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
