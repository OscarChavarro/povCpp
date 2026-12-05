//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

#ifndef ___POLYHEDRAL_BOUNDED_SOLID_SET_NON_INTERSECTING_CLASSIFIER__
#define ___POLYHEDRAL_BOUNDED_SOLID_SET_NON_INTERSECTING_CLASSIFIER__

#include "java/util/Collections.h"
#include "java/util/ArrayList.h"

#include "vsdk/toolkit/common/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/_PolyhedralBoundedSolidOperator.h"

class InfinitePlane;
class PolyhedralBoundedSolidFaceGeometry;
class PolyhedralBoundedSolid;
class _PolyhedralBoundedSolidFace;
class _PolyhedralBoundedSolidHalfEdge;
class _PolyhedralBoundedSolidLoop;
class _PolyhedralBoundedSolidVertex;

/**
Containment of points and shells, and contacts of area, for the set
operations: what decides a part of a solid that no intersection curve
crosses ([MANT1988] Sec. 15.4).

C++ counterpart of Java's `_PolyhedralBoundedSolidSetNonIntersectingClassifier`.
*/
class _PolyhedralBoundedSolidSetNonIntersectingClassifier
    : public _PolyhedralBoundedSolidOperator {
public:
    /**
    Lamina policy for the intersection of solids that share part of a face
    and nothing else: adds the shared parts to `outRes` as laminae.
    */
    static void appendContactLaminae(PolyhedralBoundedSolid* inSolidA,
        PolyhedralBoundedSolid* inSolidB, PolyhedralBoundedSolid* outRes);

    /**
    Witness test used to tell a right empty result from a lost solid
    (Fable5.2Analysis.md Stage F step 4): true when some point is interior
    to both solids, so their intersection cannot be empty. The operands
    must be intact (not consumed by a set operation).
    */
    static bool interiorsOverlap(PolyhedralBoundedSolid* solidA,
        PolyhedralBoundedSolid* solidB);

    /**
    Witness test for A \ B: true when a vertex or a face interior witness
    of `solidA` lies strictly outside `solidB`.
    */
    static bool hasBoundaryPointOutside(PolyhedralBoundedSolid* solidA,
        PolyhedralBoundedSolid* solidB);

    /**
    A point strictly inside the face (see the implementation).
    @return false when there is none (Java null)
    */
    static bool faceInteriorWitness(_PolyhedralBoundedSolidFace* face,
        Vector3Dd* out);

    /**
    Classifies `point` against `solid` (INSIDE, OUTSIDE or LIMIT), with the
    face snapshots `facePlanes` of `solid`.
    */
    static int classifyPointAgainstSolid(PolyhedralBoundedSolid* solid,
        const java::ArrayList<PolyhedralBoundedSolidFaceGeometry*>& facePlanes,
        const Vector3Dd& point);

    /**
    @param surfaceTolerance distance to the surface of the solid up to which
           the answer is LIMIT
    */
    static int classifyPointAgainstSolid(PolyhedralBoundedSolid* solid,
        const java::ArrayList<PolyhedralBoundedSolidFaceGeometry*>& facePlanes,
        const Vector3Dd& point, double surfaceTolerance);

private:
    typedef java::ArrayList<Vector3Dd> Polygon;

    /**
    Face snapshots of every face of a solid, indexed by face position,
    owned by this holder (the Java `precomputeFacePlanes` array). Only
    valid while the solid is not mutated.
    */
    class FacePlanes {
    public:
        explicit FacePlanes(PolyhedralBoundedSolid* solid);
        ~FacePlanes();
        const java::ArrayList<PolyhedralBoundedSolidFaceGeometry*>& list() const;
    private:
        java::ArrayList<PolyhedralBoundedSolidFaceGeometry*> planes;
        FacePlanes(const FacePlanes&);
        FacePlanes& operator=(const FacePlanes&);
    };

    _PolyhedralBoundedSolidSetNonIntersectingClassifier();

    static bool isConvex(_PolyhedralBoundedSolidFace* face);
    static bool hasConfirmedInteriorOverlap(PolyhedralBoundedSolid* solidA,
        PolyhedralBoundedSolid* solidB);
    static bool someFaceWitnessIsOutside(PolyhedralBoundedSolid* solidA,
        PolyhedralBoundedSolid* solidB,
        const java::ArrayList<PolyhedralBoundedSolidFaceGeometry*>& planesB);
    static double polygonArea(const Polygon& points);
    static bool coplanarFaces(_PolyhedralBoundedSolidFace* faceA,
        _PolyhedralBoundedSolidFace* faceB);
    static bool partialCoplanarFaceAreaOverlap(
        _PolyhedralBoundedSolidFace* faceA,
        _PolyhedralBoundedSolidFace* faceB);
    static Polygon coplanarFaceIntersectionPolygon(
        _PolyhedralBoundedSolidFace* faceA,
        _PolyhedralBoundedSolidFace* faceB);
    static void appendFaceVerticesInsideOther(Polygon& points,
        _PolyhedralBoundedSolidFace* source,
        _PolyhedralBoundedSolidFace* target);
    static void appendBoundaryIntersections(Polygon& points,
        _PolyhedralBoundedSolidFace* faceA,
        _PolyhedralBoundedSolidFace* faceB);
    static void appendLoopIntersections(Polygon& points,
        _PolyhedralBoundedSolidLoop* loopA,
        _PolyhedralBoundedSolidLoop* loopB,
        int dominantCoordinate);
    static void appendSegmentIntersection(Polygon& points,
        _PolyhedralBoundedSolidHalfEdge* heA,
        _PolyhedralBoundedSolidHalfEdge* heB,
        int dominantCoordinate);
    static double cross2D(const Vector2Dd& a, const Vector2Dd& b);
    static void appendUniquePoint(Polygon& points, const Vector3Dd& point);
    static void sortCoplanarPolygon(Polygon& points, const Vector3Dd& normal);
    static double coplanarPolygonAreaMagnitude(const Polygon& points,
        const Vector3Dd& normal);
    static PolyhedralBoundedSolid* createLaminaFromPolygon(
        const Polygon& points);
    static bool faceHasInteriorVertexOrEdgeMidpoint(
        _PolyhedralBoundedSolidFace* source,
        _PolyhedralBoundedSolidFace* target);
    static bool faceBoundariesCrossProperly(
        _PolyhedralBoundedSolidFace* faceA,
        _PolyhedralBoundedSolidFace* faceB);
    static bool loopsCrossProperly(_PolyhedralBoundedSolidLoop* loopA,
        _PolyhedralBoundedSolidLoop* loopB, int dominantCoordinate);
    static int dominantCoordinateForFace(_PolyhedralBoundedSolidFace* face);
    static Vector2Dd projectPointTo2D(const Vector3Dd& in,
        int dominantCoordinate);
    static double orientation2D(const Vector2Dd& a, const Vector2Dd& b,
        const Vector2Dd& c);
    static bool segmentsCrossProperly2D(const Vector2Dd& a1,
        const Vector2Dd& a2, const Vector2Dd& b1, const Vector2Dd& b2);
};

#endif
