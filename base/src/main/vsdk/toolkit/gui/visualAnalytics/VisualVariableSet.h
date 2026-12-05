#ifndef __VISUAL_VARIABLE_SET__
#define __VISUAL_VARIABLE_SET__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/gui/PresentationElement.h"
#include "vsdk/toolkit/gui/visualAnalytics/VisualDoubleVariable.h"

/**
A visual variable set is a container for visual variables used on visual
analytics widgets.

C++ port note: the set owns the variables added to `getDoubles()`, and
deletes them when it is destroyed.
*/
class VisualVariableSet : public PresentationElement {
private:
    java::ArrayList<VisualDoubleVariable*> doubles;

    VisualVariableSet(const VisualVariableSet& other);
    VisualVariableSet& operator=(const VisualVariableSet& other);

public:
    VisualVariableSet();
    virtual ~VisualVariableSet();

    /**
    @return the doubles
    */
    java::ArrayList<VisualDoubleVariable*>& getDoubles();
};

#endif
