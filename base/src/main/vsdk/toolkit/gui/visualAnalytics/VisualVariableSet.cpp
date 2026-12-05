#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/gui/visualAnalytics/VisualVariableSet.h"

VisualVariableSet::~VisualVariableSet()
{
    for ( long i = 0; i < doubles.size(); i++ ) {
        delete doubles.get(i);
    }
}

VisualVariableSet::VisualVariableSet()
{
}

java::ArrayList<VisualDoubleVariable*>& VisualVariableSet::getDoubles()
{
    return doubles;
}
