#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/_SetOperationContext.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/classification/_SetOperationCurveRay.h"

_SetOperationContext::_SetOperationContext(double reachFactor)
    : reachFactor(reachFactor)
{
}

_SetOperationContext::~_SetOperationContext()
{
    int i;

    for ( i = 0; i < ownedRays.size(); i++ ) {
        delete ownedRays.get(i);
    }
}

_SetOperationCurveRay* _SetOperationContext::newRay(const Vector3Dd& position,
    const Vector3Dd& direction)
{
    _SetOperationCurveRay* ray = new _SetOperationCurveRay(position,
        direction);

    ownedRays.add(ray);
    return ray;
}
