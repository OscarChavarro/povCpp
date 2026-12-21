//= References:                                                             =
//= [MANT1986] Mantyla Martti. "Boolean Operations of 2-Manifolds through   =
//=     Vertex Neighborhood Classification". ACM Transactions on Graphics,  =
//=     Vol. 5, No. 1, January 1986, pp. 1-29.                              =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

#ifndef ___POLYHEDRAL_BOUNDED_SOLID_SET_NEIGHBORHOOD_CLASSIFIER__
#define ___POLYHEDRAL_BOUNDED_SOLID_SET_NEIGHBORHOOD_CLASSIFIER__

#include "java/util/ArrayList.h"
#include "java/util/HashMap.h"

#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/NonManifoldBooleanResultException.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/_PolyhedralBoundedSolidOperator.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/classification/_PolyhedralBoundedSolidSetOperatorVertexFace.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/classification/_SetOperationNeighborhood.h"

class PolyhedralBoundedSolid;
class _PolyhedralBoundedSolidFace;
class _PolyhedralBoundedSolidHalfEdge;
class _PolyhedralBoundedSolidVertex;
class _SetOperationContext;
class _SetOperationCurveRay;

/**
Classifiers of the set operations (big phases 1 and 2, [MANT1988] Sec. 15.5
and 15.6): finds how the intersection curve passes through every contact
point of the two solids and inserts the null edges that separate, on each
solid, the part of its neighborhood inside the other solid from the part
outside.

Every contact is treated in the same way, as two neighborhoods with a
common centre: that of a vertex, or that of a point inside a face.

1. The directions in which the two surfaces meet are collected: an edge
along an edge, an edge in a sector, or the line of two sectors that
cross.
2. For each of them the solids are looked at in the section perpendicular
to the direction. There the surface of each solid is two half-planes, and
each half-plane is inside the other solid, outside, or on its surface with
the same or the opposite orientation. The last two are counted as inside or
outside by `countsAsInside`, the rule of [MANT1988] Sec. 15.6.2.
The curve runs along the direction when the two half-planes of a solid
differ. The answer depends on the faces around the direction only, so the
two ends of a segment of the curve agree, and both solids do.
3. The rays of the curve are taken in pairs, and each pair gives a null
edge on each solid. A pair is always next to each other around both
neighborhoods, so the null edges can be nested without crossing.

The book gives the same rules as tables of cases for sectors and edges
(Programs 15.8 to 15.11), which reclassify an edge on the surface of the
other solid from the sector in which they find it. An edge shared by the
two solids could then go with one side at one of its ends and with the
other side at the other end, and the curve did not close.

C++ counterpart of Java's `_PolyhedralBoundedSolidSetNeighborhoodClassifier`.
*/
class _PolyhedralBoundedSolidSetNeighborhoodClassifier
    : public _PolyhedralBoundedSolidOperator {
public:
    /**
    Classifies the contacts found by generate and fills `ctx.sonea`,
    `ctx.soneb` (the null edges, in pairs), `ctx.rays` and
    `ctx.insideByVertex`.
    @throws NonManifoldBooleanResultException when the parts of the two
            solids that belong to the result touch at a contact without
            being joined there by the intersection curve
    */
    static void classify(int op, PolyhedralBoundedSolid* solidA,
        PolyhedralBoundedSolid* solidB, _SetOperationContext& ctx);

    /**
    Side on which a part of the surface of `solid` is counted. Surface on
    the surface of the other solid is counted so that the result has one
    copy of it when it belongs to the result and none otherwise
    ([MANT1988] Sec. 15.6.2, Program 15.10). This is the same as growing A a
    little for the union and shrinking it for the other operations.
    */
    static bool countsAsInside(int solid, int state, int op);

    /**
    `countsAsInside` for surface on the surface of the other solid.
    */
    static bool sharedSurfaceCountsAsInside(int solid, bool sameOrientation,
        int op);

    /** True when the result takes that part of the surface of `solid`. */
    static bool isKept(int solid, bool inside, int op);

private:
    /** A contact point: its neighborhoods and the rays around each one. */
    class _Contact {
    public:
        _SetOperationNeighborhood* side[2];
        _PolyhedralBoundedSolidVertex* vertex[2];
        _PolyhedralBoundedSolidFace* face;
        java::ArrayList<_SetOperationCurveRay*> around[2];

        /** Faces of A, and the face of B on the same plane for each one. */
        java::ArrayList<_PolyhedralBoundedSolidFace*> coplanarOfA;
        java::ArrayList<_PolyhedralBoundedSolidFace*> coplanarOfB;

        _Contact();
        ~_Contact();
        void addCoplanarFaces(_PolyhedralBoundedSolidFace* faceOfA,
            _PolyhedralBoundedSolidFace* faceOfB);
        void buildNeighborhoods(
            _SetOperationNeighborhood::FaceNormals& normals);

    private:
        _Contact(const _Contact& other);
        _Contact& operator=(const _Contact& other);
    };

    /**
    What is found walking around a vertex while null edges are inserted:
    a half-edge that starts at it, or a ray in one of its corners.
    */
    class _Token {
    public:
        _PolyhedralBoundedSolidHalfEdge* halfEdge;
        _SetOperationCurveRay* ray;

        // Only used by ArrayList
        _Token() : halfEdge(nullptr), ray(nullptr) {}
        _Token(_PolyhedralBoundedSolidHalfEdge* halfEdge,
               _SetOperationCurveRay* ray)
            : halfEdge(halfEdge), ray(ray) {}
    };

    int operation;
    PolyhedralBoundedSolid* solids[2];
    _SetOperationContext& ctx;
    _SetOperationNeighborhood::FaceNormals faceNormals;

    /** Vertex or face of the other solid that each vertex touches. */
    java::HashMap<_PolyhedralBoundedSolidVertex*,
        _PolyhedralBoundedSolidVertex*> vertexContacts;
    java::HashMap<_PolyhedralBoundedSolidVertex*,
        _PolyhedralBoundedSolidFace*> faceContacts;

    java::HashMap<_PolyhedralBoundedSolidVertex*, _Contact*> contactOf;

    /** C++ port note: Java leaves the contacts to the garbage collector. */
    java::ArrayList<_Contact*> ownedContacts;

    // C++ port note: Java's `get` of the maps above, null when missing
    _PolyhedralBoundedSolidVertex* vertexContactOf(
        _PolyhedralBoundedSolidVertex* v);
    _PolyhedralBoundedSolidFace* faceContactOf(
        _PolyhedralBoundedSolidVertex* v);
    _Contact* contactAt(_PolyhedralBoundedSolidVertex* v);
    _Contact* newContact();

    ~_PolyhedralBoundedSolidSetNeighborhoodClassifier();
    _PolyhedralBoundedSolidSetNeighborhoodClassifier(int op,
        PolyhedralBoundedSolid* solidA, PolyhedralBoundedSolid* solidB,
        _SetOperationContext& ctx);
    java::ArrayList<_Contact*> contacts();
    bool isFree(_PolyhedralBoundedSolidVertex* v);
    void addVertexOnFace(_PolyhedralBoundedSolidSetOperatorVertexFace& found,
        int solidOfVertex, java::ArrayList<_Contact*>& contacts);
    bool touches(_PolyhedralBoundedSolidVertex* v,
        _PolyhedralBoundedSolidFace* face);
    void findCoplanarFaces(_Contact* contact);
    java::ArrayList<_Contact*> cornersOfOverlap(_Contact* first,
        _PolyhedralBoundedSolidFace* faceOfA,
        _PolyhedralBoundedSolidFace* faceOfB);
    bool haveDifferentDirections(
        const java::ArrayList<_PolyhedralBoundedSolidHalfEdge*>& spokes);
    java::ArrayList<_PolyhedralBoundedSolidHalfEdge*> sharedSpokes(
        _Contact* contact, _PolyhedralBoundedSolidFace* faceOfA,
        _PolyhedralBoundedSolidFace* faceOfB);
    void addSharedSpokes(_SetOperationNeighborhood* side,
        _PolyhedralBoundedSolidFace* own, _PolyhedralBoundedSolidFace* other,
        java::ArrayList<_PolyhedralBoundedSolidHalfEdge*>& shared);
    static bool areCoplanar(_Contact* contact,
        _PolyhedralBoundedSolidFace* faceOfA,
        _PolyhedralBoundedSolidFace* faceOfB);
    static bool areCoplanar(_Contact* contact, int solid, int sector,
        int otherSector);
    int sideOfSpoke(_SetOperationNeighborhood* own, int spoke,
        _SetOperationNeighborhood* other, int otherSector);
    void findRays(_Contact* contact);
    int spokeAlong(_SetOperationNeighborhood* own, int spoke,
        _SetOperationNeighborhood* other);
    int sectorAlong(_SetOperationNeighborhood* own, int spoke,
        _SetOperationNeighborhood* other);
    _SetOperationCurveRay* meeting(_Contact* contact, const Vector3Dd& vector,
        int placeA, bool alongSpokeA, int placeB, bool alongSpokeB);
    static void nameEdge(_SetOperationCurveRay* ray, int kind,
        _PolyhedralBoundedSolidHalfEdge* he);
    void addCrossing(_Contact* contact, int i, int j, int sign,
        java::ArrayList<_SetOperationCurveRay*>& meetings);
    bool crosses(_Contact* contact, int solid, int sector, int otherSector,
        int sign);
    void classifySides(_Contact* contact, _SetOperationCurveRay* ray);
    static int stateOf(const double angle[2][2],
        const int coplanarWith[2][2], int solid, int which);
    static int sectorOf(_SetOperationNeighborhood* side,
        _SetOperationCurveRay* ray, int solid, int which);
    static Vector3Dd halfPlane(_SetOperationNeighborhood* side,
        _SetOperationCurveRay* ray, int solid, int which);
    int sideOfHalfPlane(_Contact* contact, _SetOperationCurveRay* ray,
        int which, int i, int j);
    static double positive(double angle);
    static double wrapped(double angle);
    static double turn(const Vector3Dd& from, const Vector3Dd& to,
        const Vector3Dd& axis);
    bool isKept(int solid, bool inside);
    static bool comesBefore(_SetOperationCurveRay* first,
        _SetOperationCurveRay* second, int solid);
    void sortAround(_Contact* contact, int solid);
    static NonManifoldBooleanResultException touching(const Vector3Dd& point,
        const char* how);
    void checkIsolatedContact(_Contact* contact,
        java::ArrayList<_SetOperationCurveRay*>& meetings);
    void checkSingleNeighborhood(_Contact* contact);
    _SetOperationCurveRay* acrossKept(_Contact* contact,
        _SetOperationCurveRay* ray, int solid);
    void insertNullEdges(_Contact* contact);
    void findPair(java::ArrayList<_SetOperationCurveRay*>& aroundA,
        java::ArrayList<_SetOperationCurveRay*>& aroundB, int found[2]);
    static java::ArrayList<_Token> tokensAround(_Contact* contact, int solid);
    int nextVertexId(int solid);
    _PolyhedralBoundedSolidVertex* pointInsideFace(int solid,
        _SetOperationNeighborhood* side, java::ArrayList<_Token>& tokens);
    static int indexOf(java::ArrayList<_Token>& tokens,
        _SetOperationCurveRay* ray);
    _PolyhedralBoundedSolidVertex* separate(int solid,
        java::ArrayList<_Token>& tokens, _SetOperationCurveRay* first,
        _SetOperationCurveRay* second, _PolyhedralBoundedSolidVertex* center);
};

#endif
