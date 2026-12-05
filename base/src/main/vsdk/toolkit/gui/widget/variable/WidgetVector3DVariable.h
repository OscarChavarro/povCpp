#ifndef __WIDGET_VECTOR3D_VARIABLE__
#define __WIDGET_VECTOR3D_VARIABLE__

#include "vsdk/toolkit/gui/widget/variable/WidgetVariable.h"

/**
A variable of type "Vector3Dd".
*/
class WidgetVector3DVariable : public WidgetVariable {
public:
    WidgetVector3DVariable() : WidgetVariable()
    {
        this->validRange = "<(-INF, INF), (-INF, INF), (-INF, INF)>";
    }
    virtual ~WidgetVector3DVariable() {}

    virtual java::String getType() const override
    {
        return "Vector3Dd";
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
