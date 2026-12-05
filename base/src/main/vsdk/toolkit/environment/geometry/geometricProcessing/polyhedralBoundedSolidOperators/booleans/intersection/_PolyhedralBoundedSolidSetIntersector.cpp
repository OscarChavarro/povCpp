//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

#include <cmath>

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/Geometry.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/intersection/_PolyhedralBoundedSolidSetIntersector.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/fallbacks/_PolyhedralBoundedSolidIdNamespace.h"
#include "vsdk/toolkit/environment/geometry/surface/InfinitePlane.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidEulerOperators.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidFaceGeometry.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"

typedef _PolyhedralBoundedSolidSetIntersector Intersector;

namespace {

typedef java::ArrayList<PolyhedralBoundedSolidFaceGeometry*> Faces;

/** Distance, in tolerances, under which two elements touch. */
const double REACH_IN_TOLERANCES = 2.0;

}

_PolyhedralBoundedSolidSetIntersector::
    _PolyhedralBoundedSolidSetIntersector(PolyhedralBoundedSolid* a,
    PolyhedralBoundedSolid* b, double reach)
    : reachDistance(reach)
{
    solids[A] = a;
    solids[B] = b;
}

double Intersector::reach(double factor)
{
    return factor * REACH_IN_TOLERANCES * numericContext.bigEpsilon();
}

Intersector::GenerationResult Intersector::setOpGenerate(
    PolyhedralBoundedSolid* inSolidA, PolyhedralBoundedSolid* inSolidB,
    double reachFactor)
{
    _PolyhedralBoundedSolidSetIntersector intersector(inSolidA, inSolidB,
        reach(reachFactor));

    intersector.selectElements();
    intersector.joinVerticesWithVertices();
    intersector.joinVerticesWithEdges(A);
    intersector.joinVerticesWithEdges(B);
    intersector.joinEdgesWithEdges();
    intersector.joinVerticesWithFaces(A);
    intersector.joinVerticesWithFaces(B);
    intersector.joinEdgesWithFaces(A);
    intersector.joinEdgesWithFaces(B);
    return intersector.result;
}

//= Elements ===============================================================

void Intersector::selectElements()
{
    Vector3Dd boxes[2][2];
    int k;
    int i;

    box(solids[A], boxes[A]);
    box(solids[B], boxes[B]);
    for ( k = 0; k < 2; k++ ) {
        Vector3Dd* box = boxes[1 - k];

        for ( i = 0; i < solids[k]->getVerticesList().size(); i++ ) {
            _PolyhedralBoundedSolidVertex* v =
                solids[k]->getVerticesList().get(i);
            if ( boxesTouch(v->position, v->position, box[0], box[1]) ) {
                vertices[k].add(v);
            }
        }
        for ( i = 0; i < solids[k]->getEdgesList().size(); i++ ) {
            _PolyhedralBoundedSolidEdge* e =
                solids[k]->getEdgesList().get(i);
            if ( boxesTouch(start(e)->position, end(e)->position, box[0],
                     box[1]) ) {
                edges[k].add(e);
            }
        }
    }
}

void Intersector::box(PolyhedralBoundedSolid* solid, Vector3Dd corners[2])
{
    double* minMax = solid->getMinMax();

    corners[0] = Vector3Dd(minMax[0], minMax[1], minMax[2]);
    corners[1] = Vector3Dd(minMax[3], minMax[4], minMax[5]);
    delete[] minMax;
}

_PolyhedralBoundedSolidVertex* Intersector::start(
    _PolyhedralBoundedSolidEdge* e)
{
    return e->rightHalf->startingVertex;
}

_PolyhedralBoundedSolidVertex* Intersector::end(_PolyhedralBoundedSolidEdge* e)
{
    return e->leftHalf->startingVertex;
}

/** Each box is given by two opposite corners, in any order. */
bool Intersector::boxesTouch(const Vector3Dd& a, const Vector3Dd& b,
    const Vector3Dd& c, const Vector3Dd& d)
{
    return intervalsTouch(a.x(), b.x(), c.x(), d.x()) &&
        intervalsTouch(a.y(), b.y(), c.y(), d.y()) &&
        intervalsTouch(a.z(), b.z(), c.z(), d.z());
}

/** The margin covers the positions that the joins change. */
bool Intersector::intervalsTouch(double a, double b, double c, double d)
{
    double margin = 4.0 * reachDistance;

    return java::Math::max(a, b) + margin >= java::Math::min(c, d) &&
        java::Math::max(c, d) + margin >= java::Math::min(a, b);
}

//= Contacts ===============================================================

_PolyhedralBoundedSolidVertex* Intersector::vertexContactOf(
    _PolyhedralBoundedSolidVertex* v)
{
    _PolyhedralBoundedSolidVertex** found = vertexContacts.get(v);

    return found == nullptr ? nullptr : *found;
}

_PolyhedralBoundedSolidFace* Intersector::faceContactOf(
    _PolyhedralBoundedSolidVertex* v)
{
    _PolyhedralBoundedSolidFace** found = faceContacts.get(v);

    return found == nullptr ? nullptr : *found;
}

bool Intersector::isFree(_PolyhedralBoundedSolidVertex* v)
{
    return !vertexContacts.containsKey(v) && !faceContacts.containsKey(v);
}

/** True when generate found the vertex in contact with the face. */
bool Intersector::touches(_PolyhedralBoundedSolidVertex* v,
    _PolyhedralBoundedSolidFace* face)
{
    _PolyhedralBoundedSolidVertex* other = vertexContactOf(v);

    if ( other == nullptr ) {
        return faceContactOf(v) == face;
    }
    _PolyhedralBoundedSolidHalfEdge* he = other->emanatingHalfEdge;
    do {
        if ( he->parentLoop->parentFace == face ) {
            return true;
        }
        he = he->mirrorHalfEdge()->next();
    } while ( he != other->emanatingHalfEdge );
    return false;
}

/** Puts the vertex of `solid` at the position of the other one. */
void Intersector::join(int solid, _PolyhedralBoundedSolidVertex* v,
    _PolyhedralBoundedSolidVertex* other)
{
    _PolyhedralBoundedSolidSetOperatorVertexVertex contact;

    contact.va = solid == A ? v : other;
    contact.vb = solid == A ? other : v;
    v->position = other->position;
    vertexContacts.put(v, other);
    vertexContacts.put(other, v);
    result.sonvv().add(contact);
}

void Intersector::join(int solid, _PolyhedralBoundedSolidVertex* v,
    _PolyhedralBoundedSolidFace* face)
{
    _PolyhedralBoundedSolidSetOperatorVertexFace contact;

    contact.v = v;
    contact.f = face;
    faceContacts.put(v, face);
    (solid == A ? result.sonva() : result.sonvb()).add(contact);
}

/** Divides the edge; the part after `position` is a new edge. */
_PolyhedralBoundedSolidVertex* Intersector::divide(int solid,
    _PolyhedralBoundedSolidEdge* e, const Vector3Dd& position)
{
    int id = idNamespace != nullptr ?
        idNamespace->nextVertexId(solids[solid], solids[1 - solid]) :
        java::Math::max(solids[A]->getMaxVertexId(), solids[B]->getMaxVertexId()) +
            1;

    PolyhedralBoundedSolidEulerOperators::lmev(solids[solid], e->rightHalf,
        e->leftHalf->next(), id, position);
    edges[solid].add(e->rightHalf->previous()->parentEdge);
    return e->rightHalf->startingVertex;
}

//= Vertices ===============================================================

void Intersector::joinVerticesWithVertices()
{
    int i;
    int j;

    for ( i = 0; i < vertices[B].size(); i++ ) {
        _PolyhedralBoundedSolidVertex* v = vertices[B].get(i);
        _PolyhedralBoundedSolidVertex* nearest = nullptr;
        double best = reachDistance;
        for ( j = 0; j < vertices[A].size(); j++ ) {
            _PolyhedralBoundedSolidVertex* other = vertices[A].get(j);
            if ( !boxesTouch(v->position, v->position, other->position,
                     other->position) || !isFree(other) ) {
                continue;
            }
            double distance = v->position.subtract(other->position)
                .length();
            if ( distance <= best ) {
                best = distance;
                nearest = other;
            }
        }
        if ( nearest != nullptr ) {
            join(B, v, nearest);
        }
    }
}

void Intersector::joinVerticesWithEdges(int solid)
{
    java::ArrayList<_PolyhedralBoundedSolidEdge*>& others = edges[1 - solid];
    int i;
    int j;

    for ( i = 0; i < vertices[solid].size(); i++ ) {
        _PolyhedralBoundedSolidVertex* v = vertices[solid].get(i);
        _PolyhedralBoundedSolidEdge* nearest = nullptr;
        double best = reachDistance;
        if ( !isFree(v) ) {
            continue;
        }
        for ( j = 0; j < others.size(); j++ ) {
            _PolyhedralBoundedSolidEdge* e = others.get(j);
            Vector3Dd p = start(e)->position;
            Vector3Dd q = end(e)->position;
            if ( !boxesTouch(v->position, v->position, p, q) ) {
                continue;
            }
            Vector3Dd along = q.subtract(p);
            double t = v->position.subtract(p).dotProduct(along) /
                along.dotProduct(along);
            if ( !(t > 0.0 && t < 1.0) ) {
                continue;
            }
            double distance = p.add(along.multiply(t)).subtract(
                v->position).length();
            if ( distance <= best ) {
                best = distance;
                nearest = e;
            }
        }
        if ( nearest != nullptr ) {
            join(solid, v, divide(1 - solid, nearest, v->position));
        }
    }
}

void Intersector::joinVerticesWithFaces(int solid)
{
    PolyhedralBoundedSolid* other = solids[1 - solid];
    Faces faces = PolyhedralBoundedSolidFaceGeometry::of(other);
    int i;
    int j;

    for ( i = 0; i < vertices[solid].size(); i++ ) {
        _PolyhedralBoundedSolidVertex* v = vertices[solid].get(i);
        int nearest = -1;
        double best = reachDistance;
        if ( !isFree(v) ) {
            continue;
        }
        for ( j = 0; j < faces.size(); j++ ) {
            InfinitePlane* plane = faces.get(j)->getPlane();
            if ( plane == nullptr ||
                 std::fabs(plane->pointDistance(v->position)) > best ||
                 !isInside(other->getPolygonsList().get(j), faces.get(j),
                     plane->projectPoint(v->position)) ) {
                continue;
            }
            best = std::fabs(plane->pointDistance(v->position));
            nearest = j;
        }
        if ( nearest >= 0 ) {
            v->position = faces.get(nearest)->getPlane()->projectPoint(
                v->position);
            join(solid, v, other->getPolygonsList().get(nearest));
        }
    }
    PolyhedralBoundedSolidFaceGeometry::release(faces);
}

bool Intersector::isInside(_PolyhedralBoundedSolidFace* face,
    PolyhedralBoundedSolidFaceGeometry* geometry, const Vector3Dd& point)
{
    return !geometry->projectionExcludes(point,
            numericContext.epsilon()) &&
        face->testPointInside(point, numericContext.epsilon(),
            geometry->getPlane()) != Geometry::OUTSIDE;
}

//= Edges ==================================================================

void Intersector::joinEdgesWithEdges()
{
    int i;
    int j;

    for ( i = 0; i < edges[A].size(); i++ ) {
        for ( j = 0; j < edges[B].size(); j++ ) {
            _PolyhedralBoundedSolidEdge* a = edges[A].get(i);
            _PolyhedralBoundedSolidEdge* b = edges[B].get(j);
            if ( boxesTouch(start(a)->position, end(a)->position,
                     start(b)->position, end(b)->position) ) {
                joinEdges(a, b);
            }
        }
    }
}

void Intersector::joinEdges(_PolyhedralBoundedSolidEdge* a,
    _PolyhedralBoundedSolidEdge* b)
{
    if ( shareContact(a, b) ) {
        return;
    }
    Vector3Dd p = start(a)->position;
    Vector3Dd q = start(b)->position;
    Vector3Dd alongA = end(a)->position.subtract(p);
    Vector3Dd alongB = end(b)->position.subtract(q);
    Vector3Dd normal = alongA.crossProduct(alongB);
    double area = normal.dotProduct(normal);

    if ( area <= 0.0 ) {
        return;
    }
    Vector3Dd between = q.subtract(p);
    double s = between.crossProduct(alongB).dotProduct(normal) / area;
    double t = between.crossProduct(alongA).dotProduct(normal) / area;
    if ( !(s > 0.0 && s < 1.0 && t > 0.0 && t < 1.0) ||
         std::fabs(between.dotProduct(normal)) > reachDistance *
             std::sqrt(area) ) {
        return;
    }
    Vector3Dd position = p.add(alongA.multiply(s)).add(
        q.add(alongB.multiply(t))).multiply(0.5);
    join(A, divide(A, a, position), divide(B, b, position));
}

bool Intersector::shareContact(_PolyhedralBoundedSolidEdge* a,
    _PolyhedralBoundedSolidEdge* b)
{
    _PolyhedralBoundedSolidVertex* first = vertexContactOf(start(a));
    _PolyhedralBoundedSolidVertex* second = vertexContactOf(end(a));

    return (first != nullptr && (first == start(b) || first == end(b))) ||
        (second != nullptr && (second == start(b) || second == end(b)));
}

void Intersector::joinEdgesWithFaces(int solid)
{
    PolyhedralBoundedSolid* other = solids[1 - solid];
    Faces faces = PolyhedralBoundedSolidFaceGeometry::of(other);
    int i;
    int j;

    for ( i = 0; i < edges[solid].size(); i++ ) {
        _PolyhedralBoundedSolidEdge* e = edges[solid].get(i);
        for ( j = 0; j < faces.size(); j++ ) {
            if ( faces.get(j)->getPlane() != nullptr &&
                 !faces.get(j)->segmentSeparatedFrom(start(e)->position,
                     end(e)->position, reachDistance) ) {
                joinEdgeWithFace(solid, e,
                    other->getPolygonsList().get(j), faces.get(j));
            }
        }
    }
    PolyhedralBoundedSolidFaceGeometry::release(faces);
}

void Intersector::joinEdgeWithFace(int solid, _PolyhedralBoundedSolidEdge* e,
    _PolyhedralBoundedSolidFace* face,
    PolyhedralBoundedSolidFaceGeometry* geometry)
{
    Vector3Dd p = start(e)->position;
    Vector3Dd q = end(e)->position;
    double before = geometry->getPlane()->pointDistance(p);
    double after = geometry->getPlane()->pointDistance(q);

    if ( !((before < 0.0 && after > 0.0) || (before > 0.0 && after < 0.0)) ||
         touches(start(e), face) || touches(end(e), face) ) {
        return;
    }
    Vector3Dd position = p.add(q.subtract(p).multiply(
        before / (before - after)));
    if ( isInside(face, geometry, position) ) {
        join(solid, divide(solid, e, position), face);
    }
}
