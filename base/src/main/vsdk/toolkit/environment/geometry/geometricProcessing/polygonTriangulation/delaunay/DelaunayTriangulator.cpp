#include "DelaunayTriangulator.h"

#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/constrainedDelaunay/_MarkDomainInTriangulation.h"

void DelaunayTriangulator::buildMesh(const java::ArrayList<_BoundaryEdge>& boundary, _ConstrainedMesh& mesh) const
{
    insertBoundary(boundary, 0.0, mesh);
    markDomainInTriangulation(mesh);
}
