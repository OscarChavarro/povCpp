//= References:                                                             =
//= [MANT1986] Mantyla Martti. "Boolean Operations of 2-Manifolds through   =
//=     Vertex Neighborhood Classification". ACM Transactions on Graphics,  =
//=     Vol. 5, No. 1, January 1986, pp. 1-29.                              =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/classification/_SetOperationCurveRay.h"

_SetOperationCurveRay::_SetOperationCurveRay(const Vector3Dd& position,
    const Vector3Dd& direction)
    : position(position), direction(direction), segmentKind(ALONG_EDGE_OF_A),
      segmentId1(0), segmentId2(0)
{
    int k;

    for ( k = 0; k < 2; k++ ) {
        place[k] = 0;
        alongSpoke[k] = false;
        angle[k] = 0.0;
        insideBefore[k] = false;
        insideAfter[k] = false;
        end[k] = nullptr;
        face[k] = nullptr;
    }
}
