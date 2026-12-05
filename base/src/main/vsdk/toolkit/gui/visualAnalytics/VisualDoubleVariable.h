#ifndef __VISUAL_DOUBLE_VARIABLE__
#define __VISUAL_DOUBLE_VARIABLE__

#include "java/lang/String.h"
#include "vsdk/toolkit/gui/PresentationElement.h"

/**
A named value, with its description, as shown by visual analytics widgets.

C++ port note: an empty name or description stands for Java's null one.
*/
class VisualDoubleVariable : public PresentationElement {
private:
    java::String name;
    java::String description;
    double currentValue;

public:
    VisualDoubleVariable() : name(""), description(""), currentValue(0) {}
    virtual ~VisualDoubleVariable() {}

    const java::String& getName() const { return name; }
    void setName(const java::String& value) { name = value; }
    const java::String& getDescription() const { return description; }
    void setDescription(const java::String& value) { description = value; }
    double getCurrentValue() const { return currentValue; }
    void setCurrentValue(double value) { currentValue = value; }
};

#endif
