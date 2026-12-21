#include <cmath>
#include <gtest/gtest.h>
#include "vsdk/toolkit/environment/geometry/volume/Arrow.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"

// Boundary representation of an arrow along +Z: a cylinder from z = 0 and a
// cone on top of it.
static const double PI = 3.14159265358979323846;

// Volume with sign: positive when the faces look outwards.
static double brepVolume(PolyhedralBoundedSolid *solid, double *maximumZ) {
    double sum = 0;
    *maximumZ = -1.0e300;
    for ( long i = 0; i < solid->getPolygonsList().size(); i++ ) {
        _PolyhedralBoundedSolidFace *face = solid->getPolygonsList().get(i);
        for ( long j = 0; j < face->boundariesList.size(); j++ ) {
            _PolyhedralBoundedSolidHalfEdge *first = face->boundariesList.get(j)->boundaryStartHalfEdge;
            _PolyhedralBoundedSolidHalfEdge *he = first;
            do {
                const Vector3Dd a = he->startingVertex->position;
                const Vector3Dd b = he->next()->startingVertex->position;
                sum += first->startingVertex->position.dotProduct(a.crossProduct(b)) / 6.0;
                if ( a.z() > *maximumZ ) *maximumZ = a.z();
                he = he->next();
            } while ( he != first );
        }
    }
    return sum;
}

TEST(ArrowTest, ExportsTheVolumeOfTheArrowWithAnyDivisions) {
    // Base radius, head radius and divisions along the axis
    const double cases[6][3] = {{0.5, 1, 1}, {0.5, 1, 3}, {1, 0.5, 1}, {1, 0.5, 4}, {1, 1, 1}, {1, 1, 3}};
    for ( int i = 0; i < 6; i++ ) {
        // 1. Arrange
        const double base = cases[i][0], head = cases[i][1];
        Arrow arrow(2, 3, base, head);
        const double volume = PI*(2*base*base + head*head);
        double maximumZ;

        // Action
        PolyhedralBoundedSolid *solid = arrow.exportToPolyhedralBoundedSolid(60, (int)cases[i][2]);

        // Assert
        EXPECT_TRUE(PolyhedralBoundedSolidValidationEngine::validateIntermediate(solid, false));
        EXPECT_NEAR(volume, brepVolume(solid, &maximumZ), 0.01*volume);
        EXPECT_NEAR(5.0, maximumZ, 1.0e-9);
        delete solid;
    }
}
