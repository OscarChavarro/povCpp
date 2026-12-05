#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/_ConstrainedMesh.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarConstructions.h"

void insertBoundary(const java::ArrayList<_BoundaryEdge>& boundary, double edgeLength, _ConstrainedMesh& mesh)
{
    for (long edge = 0; edge < boundary.size(); ++edge) {
        const Vector2Dd& a = boundary.get(edge).start;
        const Vector2Dd& b = boundary.get(edge).end;
        int pieces = 1;
        if (edgeLength > 0.0) {
            const double length = java::Math::sqrt(_PlanarConstructions::squaredDistance(a, b));
            pieces = java::Math::max(1, static_cast<int>(java::Math::round(length / edgeLength)));
        }
        _ConstrainedMesh::VertexHandle previous = mesh.insert(a);
        for (int i = 1; i <= pieces; ++i) {
            const double t = static_cast<double>(i) / pieces;
            const Vector2Dd point = i == pieces ? b :
                Vector2Dd(a.x + t * (b.x - a.x), a.y + t * (b.y - a.y));
            const _ConstrainedMesh::VertexHandle current = mesh.insert(point);
            if (current != previous) {
                mesh.insertConstraint(previous, current);
            }
            previous = current;
        }
    }
}

double signedArea(const _ConstrainedMesh& mesh, _ConstrainedMesh::FaceHandle face)
{
    const _PlanarTriangle triangle = mesh.triangle(face);
    return _PlanarConstructions::signedArea(
        triangle.corners[0], triangle.corners[1], triangle.corners[2]);
}

double interiorArea(const _ConstrainedMesh& mesh)
{
    double area = 0.0;
    for (const _ConstrainedMesh::FaceHandle face : mesh.finiteFaceHandles()) {
        if (face->isInDomain()) {
            area += signedArea(mesh, face);
        }
    }
    return area;
}
