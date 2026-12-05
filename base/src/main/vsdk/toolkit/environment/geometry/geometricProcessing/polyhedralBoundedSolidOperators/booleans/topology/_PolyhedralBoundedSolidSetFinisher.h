//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

#ifndef ___POLYHEDRAL_BOUNDED_SOLID_SET_FINISHER__
#define ___POLYHEDRAL_BOUNDED_SOLID_SET_FINISHER__

#include "java/util/ArrayList.h"
#include "java/util/HashMap.h"

#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/_PolyhedralBoundedSolidOperator.h"

class PolyhedralBoundedSolid;
class PolyhedralBoundedSolidFaceGeometry;
class _PolyhedralBoundedSolidFace;
class _PolyhedralBoundedSolidHalfEdge;
class _SetOperationContext;

/**
Finish stage (big phase 4) for set operations, corresponding to the answer
integration step of program [MANT1988].15.15.

C++ counterpart of Java's `_PolyhedralBoundedSolidSetFinisher`.
*/
class _PolyhedralBoundedSolidSetFinisher
    : public _PolyhedralBoundedSolidOperator {
public:
    static int getLastTriangulatedFaceCount();

    /**
    Restores the planar-face invariant of [MANT1988].10.2.1. The vertices
    that the operation adds to a face are on its plane up to the tolerance
    only, and the faces that it joins can have different normals, so some
    faces of the result need to be divided in triangles.
    */
    static void triangulateNonPlanarFaces(PolyhedralBoundedSolid* solid);

    /**
    Answer of the operation when the surfaces of the solids do not cross
    ([MANT1988] Sec. 15.4): the shells of each one that the result takes.
    The solids must not have been edited.
    */
    static void finishWithoutCurve(PolyhedralBoundedSolid* solidA,
        PolyhedralBoundedSolid* solidB, PolyhedralBoundedSolid* outRes,
        int op);

    /**
    Answer integrator for the set operations ([MANT1988] Program 15.15):
    separates the solids along the null faces left by connect, takes from
    each one the parts that belong to the result and glues them.
    @param originalA solid A before the operation edited it
    @param originalB solid B before the operation edited it
    */
    static void finish(PolyhedralBoundedSolid* inSolidA,
        PolyhedralBoundedSolid* inSolidB, PolyhedralBoundedSolid* originalA,
        PolyhedralBoundedSolid* originalB, PolyhedralBoundedSolid* outRes,
        int op, _SetOperationContext& ctx);

private:
    typedef java::ArrayList<_PolyhedralBoundedSolidFace*> FaceList;
    typedef java::HashMap<_PolyhedralBoundedSolidFace*, bool> FaceSet;
    typedef java::ArrayList<PolyhedralBoundedSolidFaceGeometry*>
        FaceGeometries;

    /** Section 9.2 instrumentation: faces triangulated in the last finish. */
    static thread_local int lastTriangulatedFaceCount;

    _PolyhedralBoundedSolidSetFinisher();

    static void flood(_PolyhedralBoundedSolidFace* seed, FaceSet& reached,
        FaceList* component);
    static FaceList shellsToKeep(
        int which, PolyhedralBoundedSolid* solid,
        FaceList& cutFaces,
        PolyhedralBoundedSolid* other, int op);
    static bool shellCountsAsInside(int which,
        FaceList& shell,
        PolyhedralBoundedSolid* other, const FaceGeometries& otherFaces, int op);
    static int orientationOfSharedSurface(_PolyhedralBoundedSolidFace* face,
        const Vector3Dd& point, PolyhedralBoundedSolid* other,
        const FaceGeometries& otherFaces);
    static _PolyhedralBoundedSolidFace* openNullFace(int which,
        PolyhedralBoundedSolid* solid, _PolyhedralBoundedSolidFace* nullFace,
        _SetOperationContext& ctx, int op,
        FaceList& cutFaces);
    static void glue(PolyhedralBoundedSolid* solid,
        _PolyhedralBoundedSolidFace* faceA,
        _PolyhedralBoundedSolidFace* faceB);
    static bool isSegmentOf(_PolyhedralBoundedSolidHalfEdge* he,
        _PolyhedralBoundedSolidHalfEdge* back);
};

#endif
