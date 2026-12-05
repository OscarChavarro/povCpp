#ifndef __WIDGET_BOOLEAN_VARIABLE__
#define __WIDGET_BOOLEAN_VARIABLE__

#include "java/lang/UnsupportedOperationException.h"
#include "vsdk/toolkit/gui/widget/variable/WidgetVariable.h"

class Image;

/**
A variable of type "Boolean", whose range is always "false, true", with the
images that show its states.

C++ port note: the images belong to the caller.
*/
class WidgetBooleanVariable : public WidgetVariable {
private:
    Image* imageForTrueState;
    Image* imageForFalseState;

public:
    WidgetBooleanVariable() :
        WidgetVariable(), imageForTrueState(nullptr), imageForFalseState(nullptr)
    {
        this->validRange = "false, true";
    }

    virtual ~WidgetBooleanVariable() {}

    virtual java::String getType() const override
    {
        return "Boolean";
    }

    virtual java::String getValidRange() const override
    {
        return validRange;
    }

    Image* getImageForTrueState() const
    {
        return imageForTrueState;
    }

    Image* getImageForFalseState() const
    {
        return imageForFalseState;
    }

    /**
    @throws java::UnsupportedOperationException always: the range of a
    boolean is fixed
    */
    virtual void setValidRange(const java::String& /*vr*/) override
    {
        throw java::UnsupportedOperationException("Not supported yet.");
    }

    void setImageForTrueState(Image* imageForTrueState)
    {
        this->imageForTrueState = imageForTrueState;
    }

    void setImageForFalseState(Image* imageForFalseState)
    {
        this->imageForFalseState = imageForFalseState;
    }
};

#endif
