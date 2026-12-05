#include "java/lang/String.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/classification/_PolyhedralBoundedSolidSetOperatorVertexVertex.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"

java::String _PolyhedralBoundedSolidSetOperatorVertexVertex::toString() const
{
    java::String msg = "(" + java::String(va->toString().c_str()) + ") / (" +
        vb->toString().c_str() + "}";
    return java::String(msg.c_str());
}
