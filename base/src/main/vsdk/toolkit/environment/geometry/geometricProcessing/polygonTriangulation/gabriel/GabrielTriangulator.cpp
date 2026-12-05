#include "GabrielTriangulator.h"

#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/encroachedSegments/_TriangulationConformer2.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/constrainedDelaunay/_MarkDomainInTriangulation.h"

void GabrielTriangulator::buildMesh(const java::ArrayList<_BoundaryEdge>& boundary, _ConstrainedMesh& mesh) const
{
    insertBoundary(boundary, 0.0, mesh);
    _TriangulationConformer2<_ConstrainedMesh, _DiametralCircleCriterion<_ConstrainedMesh>>(mesh).makeConforming();
    markDomainInTriangulation(mesh);
}
