#include "java/lang/String.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/classification/_PolyhedralBoundedSolidSetOperatorVertexFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"

java::String _PolyhedralBoundedSolidSetOperatorVertexFace::toString() const
{
    java::String msg = "{" + java::String(v->toString().c_str()) + " / " +
        f->toString().c_str() + "}";
    return java::String(msg.c_str());
}
