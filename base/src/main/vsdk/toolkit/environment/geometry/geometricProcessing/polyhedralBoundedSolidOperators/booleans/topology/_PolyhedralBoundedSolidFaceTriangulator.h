#ifndef ___POLYHEDRAL_BOUNDED_SOLID_FACE_TRIANGULATOR__
#define ___POLYHEDRAL_BOUNDED_SOLID_FACE_TRIANGULATOR__

#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidNumericPolicy.h"

class PolyhedralBoundedSolid;
class _PolyhedralBoundedSolidFace;
class _PolyhedralBoundedSolidHalfEdge;
class _PolyhedralBoundedSolidLoop;

/**
Divides one face of a solid in triangles with Euler operators, without new
vertices. It is for faces whose vertices are not on one plane: everything
is decided on their projection along the mean normal of the face. The rings
are joined to the outer loop with an edge first, and then the ears are cut
off one by one.

C++ counterpart of Java's `_PolyhedralBoundedSolidFaceTriangulator`.
*/
class _PolyhedralBoundedSolidFaceTriangulator {
public:
    /**
    Divides the face.
    @return the number of faces added; the face may keep more than three
    vertices when its boundary crosses itself in the projection
    */
    static int triangulate(PolyhedralBoundedSolid* solid,
        _PolyhedralBoundedSolidFace* face);

private:
    PolyhedralBoundedSolid* solid;
    _PolyhedralBoundedSolidFace* face;
    PolyhedralBoundedSolidNumericPolicy::ToleranceContext numericContext;
    Vector3Dd normal;

    _PolyhedralBoundedSolidFaceTriangulator(PolyhedralBoundedSolid* solid,
        _PolyhedralBoundedSolidFace* face, const Vector3Dd& normal);

    static bool meanNormal(_PolyhedralBoundedSolidLoop* loop, Vector3Dd* out);
    static const Vector3Dd& position(_PolyhedralBoundedSolidHalfEdge* he);
    double turn(const Vector3Dd& a, const Vector3Dd& b,
        const Vector3Dd& c) const;
    bool joinRings();
    bool pointsInside(_PolyhedralBoundedSolidHalfEdge* he,
        const Vector3Dd& target) const;
    bool isFree(_PolyhedralBoundedSolidHalfEdge* outer,
        _PolyhedralBoundedSolidHalfEdge* inner) const;
    static bool isEnd(_PolyhedralBoundedSolidHalfEdge* he,
        _PolyhedralBoundedSolidHalfEdge* outer,
        _PolyhedralBoundedSolidHalfEdge* inner);
    int cutEars();
    _PolyhedralBoundedSolidHalfEdge* findEar(
        _PolyhedralBoundedSolidHalfEdge* start) const;
    double sineOfEar(_PolyhedralBoundedSolidHalfEdge* he) const;
    bool isEmpty(_PolyhedralBoundedSolidHalfEdge* ear) const;
    bool isLeftOrOn(_PolyhedralBoundedSolidHalfEdge* a,
        _PolyhedralBoundedSolidHalfEdge* b,
        _PolyhedralBoundedSolidHalfEdge* p) const;
};

#endif
