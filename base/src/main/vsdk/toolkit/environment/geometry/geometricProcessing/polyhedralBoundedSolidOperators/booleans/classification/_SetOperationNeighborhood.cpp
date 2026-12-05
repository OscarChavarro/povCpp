//= References:                                                             =
//= [MANT1986] Mantyla Martti. "Boolean Operations of 2-Manifolds through   =
//=     Vertex Neighborhood Classification". ACM Transactions on Graphics,  =
//=     Vol. 5, No. 1, January 1986, pp. 1-29.                              =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

#include <cmath>

#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "java/util/HashMap.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/SolidOperationFailedException.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/classification/_SetOperationNeighborhood.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"

_SetOperationNeighborhood::_SetOperationNeighborhood(
    _PolyhedralBoundedSolidVertex* vertex, FaceNormals& faceNormals)
    : position(vertex->position), face(nullptr)
{
    _PolyhedralBoundedSolidHalfEdge* he = vertex->emanatingHalfEdge;
    int i;

    do {
        spokes.add(he);
        spokeVectors.add(vectorOf(he));
        normals.add(unitNormal(he->parentLoop->parentFace, faceNormals));
        he = he->mirrorHalfEdge()->next();
    } while ( he != vertex->emanatingHalfEdge );

    for ( i = 0; i < spokes.size(); i++ ) {
        Vector3Dd own = onPlane(spokeVectors.get(i), normals.get(i));
        Vector3Dd previous = spokeVectors.get(previousSpoke(i));
        references.add(own);
        double angle = angleFrom(own, normals.get(i), previous);
        angles.add(angle > 0.0 ? angle : 2.0 * M_PI);
    }
}

_SetOperationNeighborhood::_SetOperationNeighborhood(
    _PolyhedralBoundedSolidFace* face, const Vector3Dd& position,
    FaceNormals& faceNormals)
    : position(position), face(face)
{
    Vector3Dd normal = unitNormal(face, faceNormals);
    Vector3Dd axis(0, 1, 0);

    if ( std::fabs(normal.x()) < 0.7 ) {
        axis = Vector3Dd(1, 0, 0);
    }
    normals.add(normal);
    references.add(onPlane(axis, normal));
    angles.add(2.0 * M_PI);
}

Vector3Dd _SetOperationNeighborhood::vectorOf(
    _PolyhedralBoundedSolidHalfEdge* he)
{
    return he->next()->startingVertex->position.subtract(
        he->startingVertex->position);
}

Vector3Dd _SetOperationNeighborhood::unitNormal(
    _PolyhedralBoundedSolidFace* face, FaceNormals& faceNormals)
{
    const Vector3Dd* known = faceNormals.get(face);

    if ( known != nullptr ) {
        return *known;
    }
    if ( !face->hasContainingPlane() ) {
        java::String message =
            java::String("Boolean operation found face ") +
            java::String::valueOf(face->id) +
            " without a plane at a contact point";
        throw SolidOperationFailedException(message);
    }
    Vector3Dd normal = face->containingPlaneNormal().normalized();
    faceNormals.put(face, normal);
    return normal;
}

Vector3Dd _SetOperationNeighborhood::onPlane(const Vector3Dd& v,
    const Vector3Dd& normal)
{
    return v.subtract(normal.multiply(v.dotProduct(normal))).normalized();
}

/** Counterclockwise angle about `normal`, in [0, 2 pi). */
double _SetOperationNeighborhood::angleFrom(const Vector3Dd& reference,
    const Vector3Dd& normal, const Vector3Dd& v)
{
    double angle = std::atan2(
        normal.crossProduct(reference).dotProduct(v),
        reference.dotProduct(v));

    return angle < 0.0 ? angle + 2.0 * M_PI : angle;
}

int _SetOperationNeighborhood::numberOfSectors() const
{
    return (int)normals.size();
}

int _SetOperationNeighborhood::previousSpoke(int i) const
{
    return i == 0 ? (int)spokes.size() - 1 : i - 1;
}

int _SetOperationNeighborhood::nextSector(int i) const
{
    return i == normals.size() - 1 ? 0 : i + 1;
}

_PolyhedralBoundedSolidFace* _SetOperationNeighborhood::faceOfSector(
    int i) const
{
    return face != nullptr ? face : spokes.get(i)->parentLoop->parentFace;
}

_PolyhedralBoundedSolidVertex* _SetOperationNeighborhood::spokeEnd(
    int i) const
{
    return spokes.get(i)->next()->startingVertex;
}

double _SetOperationNeighborhood::angleOfSector(int sector) const
{
    return angles.get(sector);
}

double _SetOperationNeighborhood::angleInSector(int sector,
    const Vector3Dd& direction) const
{
    return angleFrom(references.get(sector), normals.get(sector), direction);
}

bool _SetOperationNeighborhood::sectorContains(int sector,
    const Vector3Dd& direction) const
{
    double angle = angleInSector(sector, direction);

    return face != nullptr || (angle > 0.0 && angle < angles.get(sector));
}

Vector3Dd _SetOperationNeighborhood::directionInSector(int sector,
    double fraction) const
{
    Vector3Dd u = references.get(sector);
    Vector3Dd v = normals.get(sector).crossProduct(u);
    double angle = fraction * angles.get(sector);

    return u.multiply(std::cos(angle)).add(v.multiply(std::sin(angle)));
}

bool _SetOperationNeighborhood::pointsInside(const Vector3Dd& direction) const
{
    int i;
    int j;

    if ( face != nullptr ) {
        return direction.dotProduct(normals.get(0)) < 0.0;
    }
    double bestMargin = -1.0;
    bool inside = false;
    for ( i = 0; i < normals.size(); i++ ) {
        Vector3Dd target = directionInSector(i, 0.4142);
        Vector3Dd arc = direction.crossProduct(target);
        if ( arc.length() < 1.0e-6 ) {
            continue;
        }
        arc = arc.normalized();
        double nearest = angleFrom(direction, arc, target);
        double margin = std::fabs(direction.dotProduct(normals.get(i)));
        bool answer = direction.dotProduct(normals.get(i)) < 0.0;
        for ( j = 0; j < normals.size(); j++ ) {
            Vector3Dd hit = arc.crossProduct(normals.get(j));
            if ( j == i || hit.length() < 1.0e-9 ) {
                continue;
            }
            hit = hit.normalized();
            double t = angleFrom(direction, arc, hit);
            if ( t > M_PI ) {
                hit = hit.multiply(-1.0);
                t = t - M_PI;
            }
            if ( t >= nearest || !sectorContains(j, hit) ) {
                continue;
            }
            nearest = t;
            margin = std::fabs(direction.dotProduct(normals.get(j)));
            double toSpokes = distanceToSpokes(hit);
            if ( toSpokes < margin ) {
                margin = toSpokes;
            }
            answer = direction.dotProduct(normals.get(j)) < 0.0;
        }
        if ( margin > bestMargin ) {
            bestMargin = margin;
            inside = answer;
        }
    }
    return inside;
}

double _SetOperationNeighborhood::distanceToSpokes(
    const Vector3Dd& direction) const
{
    double best = 2.0;
    int i;

    for ( i = 0; i < spokeVectors.size(); i++ ) {
        double distance = direction.distance(
            spokeVectors.get(i).normalized());
        if ( distance < best ) {
            best = distance;
        }
    }
    return best;
}
