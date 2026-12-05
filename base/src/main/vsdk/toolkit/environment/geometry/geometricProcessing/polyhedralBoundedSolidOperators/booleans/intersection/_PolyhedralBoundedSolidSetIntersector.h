//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

#ifndef ___POLYHEDRAL_BOUNDED_SOLID_SET_INTERSECTOR__
#define ___POLYHEDRAL_BOUNDED_SOLID_SET_INTERSECTOR__

#include "java/util/ArrayList.h"
#include "java/util/HashMap.h"

#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/_PolyhedralBoundedSolidOperator.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/classification/_PolyhedralBoundedSolidSetOperatorVertexFace.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/classification/_PolyhedralBoundedSolidSetOperatorVertexVertex.h"

class PolyhedralBoundedSolid;
class PolyhedralBoundedSolidFaceGeometry;
class _PolyhedralBoundedSolidEdge;
class _PolyhedralBoundedSolidFace;
class _PolyhedralBoundedSolidVertex;

/**
Big phase 0 of the set operations: finds the points where the boundaries of
the two solids touch and makes each one a vertex, so that only vertex/vertex
and vertex/face contacts are left ([MANT1988] Sec. 15.3, Program 15.2).

The book tests every edge with every face and finds the contacts with the
boundary of the face on the way. Inside the tolerance such tests can
disagree: a vertex can be on an edge, and next to it the edge of that vertex
can cross a face of that edge. Here the contacts are found from the smallest
element to the largest one, and what has a contact already is not tested
again: vertices with vertices, vertices with edges, edges with edges,
vertices with faces and edges with faces. Both solids are given the same
position at a contact.

C++ counterpart of Java's `_PolyhedralBoundedSolidSetIntersector`.
*/
class _PolyhedralBoundedSolidSetIntersector
    : public _PolyhedralBoundedSolidOperator {
public:
    typedef java::ArrayList<_PolyhedralBoundedSolidSetOperatorVertexVertex>
        VertexVertexList;
    typedef java::ArrayList<_PolyhedralBoundedSolidSetOperatorVertexFace>
        VertexFaceList;

    static const int A = 0;
    static const int B = 1;

    /** Lists of contacts, as in program [MANT1988].15.1. */
    class GenerationResult {
    private:
        VertexVertexList sonvvList;
        VertexFaceList sonvaList;
        VertexFaceList sonvbList;

    public:
        VertexVertexList& sonvv() { return sonvvList; }
        VertexFaceList& sonva() { return sonvaList; }
        VertexFaceList& sonvb() { return sonvbList; }
    };

    /**
    Distance under which two elements touch.
    @param factor part of the usual one
    */
    static double reach(double factor);

    static GenerationResult setOpGenerate(PolyhedralBoundedSolid* inSolidA,
        PolyhedralBoundedSolid* inSolidB, double reachFactor);

private:
    PolyhedralBoundedSolid* solids[2];
    double reachDistance;
    GenerationResult result;

    /** Vertex or face of the other solid that each vertex touches. */
    java::HashMap<_PolyhedralBoundedSolidVertex*,
        _PolyhedralBoundedSolidVertex*> vertexContacts;
    java::HashMap<_PolyhedralBoundedSolidVertex*,
        _PolyhedralBoundedSolidFace*> faceContacts;

    /** Elements of each solid that are in the box of the other one. */
    java::ArrayList<_PolyhedralBoundedSolidVertex*> vertices[2];
    java::ArrayList<_PolyhedralBoundedSolidEdge*> edges[2];

    // C++ port note: Java's `get` of the maps above, null when missing
    _PolyhedralBoundedSolidVertex* vertexContactOf(
        _PolyhedralBoundedSolidVertex* v);
    _PolyhedralBoundedSolidFace* faceContactOf(
        _PolyhedralBoundedSolidVertex* v);

    _PolyhedralBoundedSolidSetIntersector(PolyhedralBoundedSolid* a,
        PolyhedralBoundedSolid* b, double reach);
    void selectElements();
    static void box(PolyhedralBoundedSolid* solid, Vector3Dd corners[2]);
    static _PolyhedralBoundedSolidVertex* start(
        _PolyhedralBoundedSolidEdge* e);
    static _PolyhedralBoundedSolidVertex* end(_PolyhedralBoundedSolidEdge* e);
    bool boxesTouch(const Vector3Dd& a, const Vector3Dd& b, const Vector3Dd& c,
        const Vector3Dd& d);
    bool intervalsTouch(double a, double b, double c, double d);
    bool isFree(_PolyhedralBoundedSolidVertex* v);
    bool touches(_PolyhedralBoundedSolidVertex* v,
        _PolyhedralBoundedSolidFace* face);
    void join(int solid, _PolyhedralBoundedSolidVertex* v,
        _PolyhedralBoundedSolidVertex* other);
    void join(int solid, _PolyhedralBoundedSolidVertex* v,
        _PolyhedralBoundedSolidFace* face);
    _PolyhedralBoundedSolidVertex* divide(int solid,
        _PolyhedralBoundedSolidEdge* e, const Vector3Dd& position);
    void joinVerticesWithVertices();
    void joinVerticesWithEdges(int solid);
    void joinVerticesWithFaces(int solid);
    bool isInside(_PolyhedralBoundedSolidFace* face,
        PolyhedralBoundedSolidFaceGeometry* geometry, const Vector3Dd& point);
    void joinEdgesWithEdges();
    void joinEdges(_PolyhedralBoundedSolidEdge* a,
        _PolyhedralBoundedSolidEdge* b);
    bool shareContact(_PolyhedralBoundedSolidEdge* a,
        _PolyhedralBoundedSolidEdge* b);
    void joinEdgesWithFaces(int solid);
    void joinEdgeWithFace(int solid, _PolyhedralBoundedSolidEdge* e,
        _PolyhedralBoundedSolidFace* face,
        PolyhedralBoundedSolidFaceGeometry* geometry);
};

#endif
