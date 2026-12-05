#ifndef CONSTRAINED_MESH_H
#define CONSTRAINED_MESH_H

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/constrainedDelaunay/_ConstrainedDelaunayTriangulation2.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/constrainedDelaunay/_DelaunayMeshFaceBase2.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/constrainedDelaunay/_DelaunayMeshVertexBase2.h"

// Triangulation shared by all the algorithms, and the operations on it that do
// not belong to any of them.

typedef _TriangulationDataStructure2<
    _DelaunayMeshVertexBase2<>,
    _DelaunayMeshFaceBase2<>> _ConstrainedMeshDataStructure;
typedef _ConstrainedDelaunayTriangulation2<_ConstrainedMeshDataStructure> _ConstrainedMesh;

class _BoundaryEdge {
public:
    Vector2Dd start;
    Vector2Dd end;
};

// Splits long boundary edges into equal pieces close to the desired length.
// Edges are not split when the length is zero.
void insertBoundary(const java::ArrayList<_BoundaryEdge>& boundary, double edgeLength, _ConstrainedMesh& mesh);

double signedArea(const _ConstrainedMesh& mesh, _ConstrainedMesh::FaceHandle face);
double interiorArea(const _ConstrainedMesh& mesh);

#endif
