#include <cfloat>

#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/topology/_PolyhedralBoundedSolidFaceTriangulator.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidEulerOperators.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"

typedef _PolyhedralBoundedSolidFaceTriangulator FaceTriangulator;

_PolyhedralBoundedSolidFaceTriangulator::_PolyhedralBoundedSolidFaceTriangulator(
    PolyhedralBoundedSolid* solid, _PolyhedralBoundedSolidFace* face,
    const Vector3Dd& normal)
    : solid(solid), face(face),
      numericContext(PolyhedralBoundedSolidNumericPolicy::forFace(face)),
      normal(normal)
{
}

int FaceTriangulator::triangulate(PolyhedralBoundedSolid* solid,
    _PolyhedralBoundedSolidFace* face)
{
    Vector3Dd normal;

    if ( !meanNormal(face->boundariesList.get(0), &normal) ) {
        return 0;
    }
    _PolyhedralBoundedSolidFaceTriangulator triangulator(solid, face, normal);
    if ( !triangulator.joinRings() ) {
        return 0;
    }
    return triangulator.cutEars();
}

/**
Unit vector of the area of the loop (Newell).
@return false (Java null) without area
*/
bool FaceTriangulator::meanNormal(_PolyhedralBoundedSolidLoop* loop,
    Vector3Dd* out)
{
    Vector3Dd origin = loop->boundaryStartHalfEdge->startingVertex->position;
    Vector3Dd area(0, 0, 0);
    _PolyhedralBoundedSolidHalfEdge* he = loop->boundaryStartHalfEdge;

    do {
        area = area.add(position(he).subtract(origin).crossProduct(
            position(he->next()).subtract(origin)));
        he = he->next();
    } while ( he != loop->boundaryStartHalfEdge );
    if ( !(area.length() > 0.0) ) {
        return false;
    }
    *out = area.multiply(1.0 / area.length());
    return true;
}

const Vector3Dd& FaceTriangulator::position(
    _PolyhedralBoundedSolidHalfEdge* he)
{
    return he->startingVertex->position;
}

/** Twice the area of the projected triangle, positive on the left. */
double FaceTriangulator::turn(const Vector3Dd& a, const Vector3Dd& b,
    const Vector3Dd& c) const
{
    return b.subtract(a).crossProduct(c.subtract(a)).dotProduct(normal);
}

//= Rings ==================================================================

/** Joins each ring with the outer loop by the shortest free segment. */
bool FaceTriangulator::joinRings()
{
    while ( face->boundariesList.size() > 1 ) {
        _PolyhedralBoundedSolidHalfEdge* bestOuter = nullptr;
        _PolyhedralBoundedSolidHalfEdge* bestInner = nullptr;
        double best = DBL_MAX;
        _PolyhedralBoundedSolidLoop* outerLoop = face->boundariesList.get(0);
        int i;
        int j;
        int k;

        for ( i = 1; i < face->boundariesList.size(); i++ ) {
            _PolyhedralBoundedSolidLoop* ring = face->boundariesList.get(i);
            for ( j = 0; j < outerLoop->halfEdgesList.size(); j++ ) {
                for ( k = 0; k < ring->halfEdgesList.size(); k++ ) {
                    _PolyhedralBoundedSolidHalfEdge* outer =
                        outerLoop->halfEdgesList.get(j);
                    _PolyhedralBoundedSolidHalfEdge* inner =
                        ring->halfEdgesList.get(k);
                    double length = position(outer).subtract(
                        position(inner)).length();
                    if ( length < best &&
                         pointsInside(outer, position(inner)) &&
                         isFree(outer, inner) ) {
                        best = length;
                        bestOuter = outer;
                        bestInner = inner;
                    }
                }
            }
        }
        if ( bestOuter == nullptr ) {
            return false;
        }
        PolyhedralBoundedSolidEulerOperators::lmekr(solid, bestOuter,
            bestInner);
    }
    return true;
}

/** True when `target` is in the angle of the loop at the start of `he`. */
bool FaceTriangulator::pointsInside(_PolyhedralBoundedSolidHalfEdge* he,
    const Vector3Dd& target) const
{
    Vector3Dd before = position(he->previous());
    Vector3Dd corner = position(he);
    Vector3Dd after = position(he->next());
    bool leftOfAfter = turn(corner, after, target) > 0.0;
    bool leftOfBefore = turn(before, corner, target) > 0.0;

    return turn(before, corner, after) >= 0.0 ?
        leftOfAfter && leftOfBefore : leftOfAfter || leftOfBefore;
}

/** True when no edge of the face touches the segment between two ends. */
bool FaceTriangulator::isFree(_PolyhedralBoundedSolidHalfEdge* outer,
    _PolyhedralBoundedSolidHalfEdge* inner) const
{
    Vector3Dd a = position(outer);
    Vector3Dd b = position(inner);
    int i;
    int j;

    for ( i = 0; i < face->boundariesList.size(); i++ ) {
        _PolyhedralBoundedSolidLoop* loop = face->boundariesList.get(i);
        for ( j = 0; j < loop->halfEdgesList.size(); j++ ) {
            _PolyhedralBoundedSolidHalfEdge* he = loop->halfEdgesList.get(j);
            if ( isEnd(he, outer, inner) ||
                 isEnd(he->next(), outer, inner) ) {
                continue;
            }
            Vector3Dd c = position(he);
            Vector3Dd d = position(he->next());
            if ( turn(a, b, c) * turn(a, b, d) <= 0.0 &&
                 turn(c, d, a) * turn(c, d, b) <= 0.0 ) {
                return false;
            }
        }
    }
    return true;
}

bool FaceTriangulator::isEnd(_PolyhedralBoundedSolidHalfEdge* he,
    _PolyhedralBoundedSolidHalfEdge* outer,
    _PolyhedralBoundedSolidHalfEdge* inner)
{
    return he->startingVertex == outer->startingVertex ||
        he->startingVertex == inner->startingVertex;
}

//= Ears ===================================================================

int FaceTriangulator::cutEars()
{
    _PolyhedralBoundedSolidHalfEdge* start =
        face->boundariesList.get(0)->boundaryStartHalfEdge;
    int added = 0;

    while ( start->parentLoop->halfEdgesList.size() > 3 ) {
        _PolyhedralBoundedSolidHalfEdge* ear = findEar(start);
        if ( ear == nullptr ) {
            return added;
        }
        _PolyhedralBoundedSolidHalfEdge* next = ear->next();
        if ( PolyhedralBoundedSolidEulerOperators::lmef(solid, next,
                 ear->previous(), solid->getMaxFaceId() + 1) == nullptr ) {
            return added;
        }
        added++;
        start = next;
    }
    return added;
}

/**
The first ear whose triangle has well separated sides, or else the one
with the widest angle. The triangle of an ear is inside the face.
*/
_PolyhedralBoundedSolidHalfEdge* FaceTriangulator::findEar(
    _PolyhedralBoundedSolidHalfEdge* start) const
{
    _PolyhedralBoundedSolidHalfEdge* he = start;
    _PolyhedralBoundedSolidHalfEdge* best = nullptr;
    double bestSine = 0.0;

    do {
        double sine = sineOfEar(he);
        if ( sine > bestSine && isEmpty(he) ) {
            if ( sine > numericContext.unitVectorTolerance() * 10.0 ) {
                return he;
            }
            bestSine = sine;
            best = he;
        }
        he = he->next();
    } while ( he != start );
    return best;
}

/** Sine of the smallest angle of the ear, 0 when it is not convex. */
double FaceTriangulator::sineOfEar(_PolyhedralBoundedSolidHalfEdge* he) const
{
    Vector3Dd a = position(he->previous());
    Vector3Dd b = position(he);
    Vector3Dd c = position(he->next());
    double area = turn(a, b, c);
    double ab = b.subtract(a).length();
    double bc = c.subtract(b).length();
    double ca = a.subtract(c).length();
    double greatest = ab * bc;

    if ( area <= 0.0 || ab <= numericContext.epsilon() ||
         bc <= numericContext.epsilon() || ca <= numericContext.epsilon() ) {
        return 0.0;
    }
    if ( bc * ca > greatest ) {
        greatest = bc * ca;
    }
    if ( ca * ab > greatest ) {
        greatest = ca * ab;
    }
    return area / greatest;
}

/** True when no other vertex of the loop is in the triangle. */
bool FaceTriangulator::isEmpty(_PolyhedralBoundedSolidHalfEdge* ear) const
{
    _PolyhedralBoundedSolidHalfEdge* previous = ear->previous();
    _PolyhedralBoundedSolidHalfEdge* next = ear->next();
    _PolyhedralBoundedSolidHalfEdge* he = next->next();

    for ( ; he != previous; he = he->next() ) {
        if ( he->startingVertex != previous->startingVertex &&
             he->startingVertex != ear->startingVertex &&
             he->startingVertex != next->startingVertex &&
             isLeftOrOn(previous, ear, he) && isLeftOrOn(ear, next, he) &&
             isLeftOrOn(next, previous, he) ) {
            return false;
        }
    }
    return true;
}

bool FaceTriangulator::isLeftOrOn(_PolyhedralBoundedSolidHalfEdge* a,
    _PolyhedralBoundedSolidHalfEdge* b,
    _PolyhedralBoundedSolidHalfEdge* p) const
{
    return turn(position(a), position(b), position(p)) >=
        -numericContext.epsilon() *
        position(b).subtract(position(a)).length();
}
