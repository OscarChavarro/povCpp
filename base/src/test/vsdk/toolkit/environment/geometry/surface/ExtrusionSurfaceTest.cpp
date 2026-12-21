#include <cmath>
#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingQuery.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidModeler.h"
#include "vsdk/toolkit/environment/geometry/surface/ExtrusionSurface.h"
#include "vsdk/toolkit/environment/geometry/volume/Box.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidTopologySummary.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"

// Cross sections swept along spines, as the VRML Extrusion.

namespace {

const double TOLERANCE = 1.0e-9;

java::ArrayList<Vector2Dd> section(const double (*xz)[2], int n) {
    java::ArrayList<Vector2Dd> result;
    for ( int i = 0; i < n; i++ ) {
        result.add(Vector2Dd(xz[i][0], xz[i][1]));
    }
    return result;
}

java::ArrayList<Vector3Dd> path(const double (*xyz)[3], int n) {
    java::ArrayList<Vector3Dd> result;
    for ( int i = 0; i < n; i++ ) {
        result.add(Vector3Dd(xyz[i][0], xyz[i][1], xyz[i][2]));
    }
    return result;
}

const double SQUARE[5][2] = { {1, 1}, {1, -1}, {-1, -1}, {-1, 1}, {1, 1} };
const double UP[2][3] = { {0, 0, 0}, {0, 1, 0} };

/// The VRML default: a unit square along +Y, capped
ExtrusionSurface defaultExtrusion(bool caps) {
    return ExtrusionSurface(section(SQUARE, 5), path(UP, 2), java::ArrayList<Vector2Dd>(),
        java::ArrayList<Vector3Dd>(), java::ArrayList<double>(), caps, caps, true, true, true, 0);
}

double firstHit(const Geometry& geometry, const Ray& ray, RayHit* hit) {
    return geometry.doIntersectionFirstHit(ray, hit) ? hit->getHitDistance() : -1.0;
}

double brepVolume(PolyhedralBoundedSolid* solid) {
    double sum = 0;
    for ( long i = 0; i < solid->getPolygonsList().size(); i++ ) {
        _PolyhedralBoundedSolidFace* face = solid->getPolygonsList().get(i);
        for ( long j = 0; j < face->boundariesList.size(); j++ ) {
            _PolyhedralBoundedSolidHalfEdge* first = face->boundariesList.get(j)->boundaryStartHalfEdge;
            _PolyhedralBoundedSolidHalfEdge* he = first;
            do {
                const Vector3Dd a = he->startingVertex->position;
                const Vector3Dd b = he->next()->startingVertex->position;
                sum += first->startingVertex->position.dotProduct(a.crossProduct(b)) / 6.0;
                he = he->next();
            } while ( he != first );
        }
    }
    return sum;
}

}

TEST(ExtrusionSurfaceTest, TheDefaultIsACappedBoxLookingOut) {
    // 1. Arrange
    ExtrusionSurface box = defaultExtrusion(true);
    RayHit side(RayHit::DETAIL_POINT | RayHit::DETAIL_NORMAL | RayHit::DETAIL_UV, false);
    RayHit top(RayHit::DETAIL_NORMAL | RayHit::DETAIL_UV, false);
    RayHit bottom(RayHit::DETAIL_NORMAL, false);

    // Action
    const double sideT = firstHit(box, Ray::fromAffine(Vector3Dd(5, 0.25, 0.5), Vector3Dd(-1, 0, 0)), &side);
    const double topT = firstHit(box, Ray::fromAffine(Vector3Dd(0.5, 5, 0), Vector3Dd(0, -1, 0)), &top);
    const double bottomT = firstHit(box, Ray::fromAffine(Vector3Dd(0, -5, 0), Vector3Dd(0, 1, 0)), &bottom);
    PolyhedralBoundedSolid* solid = box.exportToPolyhedralBoundedSolid();

    // Assert
    EXPECT_NEAR(4.0, sideT, TOLERANCE);
    EXPECT_NEAR(0, side.normal.subtract(Vector3Dd(1, 0, 0)).length(), TOLERANCE);
    // A quarter of the edge from (1, 1) to (1, -1), which is a quarter of the square's length
    EXPECT_NEAR(0.25 / 4, side.u, TOLERANCE);
    EXPECT_NEAR(0.25, side.v, TOLERANCE);
    EXPECT_NEAR(4.0, topT, TOLERANCE);
    EXPECT_NEAR(0, top.normal.subtract(Vector3Dd(0, 1, 0)).length(), TOLERANCE);
    EXPECT_NEAR(0.75, top.u, TOLERANCE);
    EXPECT_NEAR(0.5, top.v, TOLERANCE);
    EXPECT_NEAR(5.0, bottomT, TOLERANCE);
    EXPECT_NEAR(0, bottom.normal.subtract(Vector3Dd(0, -1, 0)).length(), TOLERANCE);
    // 8 side triangles and 2 caps
    EXPECT_EQ(10, box.getPolygonCount());
    ASSERT_NE(nullptr, solid);
    EXPECT_TRUE(PolyhedralBoundedSolidValidationEngine::validateIntermediate(solid, false));
    EXPECT_NEAR(4.0, brepVolume(solid), TOLERANCE);
    delete solid;
}

TEST(ExtrusionSurfaceTest, ScaleOrientationAndAStraightSpineAlongX) {
    // 1. Arrange
    // A quarter turn about the spine's Y at the second point, and scale 2
    const double alongX[2][3] = { {0, 0, 0}, {3, 0, 0} };
    java::ArrayList<Vector2Dd> scales;
    scales.add(Vector2Dd(1, 1));
    scales.add(Vector2Dd(2, 2));
    java::ArrayList<Vector3Dd> axes;
    java::ArrayList<double> angles;
    axes.add(Vector3Dd(0, 1, 0));
    angles.add(0.0);
    ExtrusionSurface surface(section(SQUARE, 5), path(alongX, 2), scales, axes, angles,
        false, true, true, true, true, 0);
    RayHit end(RayHit::DETAIL_NORMAL, false);

    // Action
    // The end cap is at x = 3, a square of half side 2, looking along +X
    const double endT = firstHit(surface, Ray::fromAffine(Vector3Dd(8, 1.9, 0), Vector3Dd(-1, 0, 0)), &end);
    RayHit miss;
    const double outsideT = firstHit(surface, Ray::fromAffine(Vector3Dd(8, 2.1, 0), Vector3Dd(-1, 0, 0)), &miss);

    // Assert
    EXPECT_NEAR(5.0, endT, TOLERANCE);
    EXPECT_NEAR(0, end.normal.subtract(Vector3Dd(1, 0, 0)).length(), TOLERANCE);
    EXPECT_EQ(-1.0, outsideT);
}

TEST(ExtrusionSurfaceTest, OrientationTwistsTheCrossSection) {
    // 1. Arrange
    // An eighth of a turn at the top: the square's corner (1, 1) goes to x = sqrt(2)
    const double twoPoints[2][3] = { {0, 0, 0}, {0, 2, 0} };
    java::ArrayList<Vector3Dd> axes;
    java::ArrayList<double> angles;
    axes.add(Vector3Dd(0, 1, 0));
    axes.add(Vector3Dd(0, 1, 0));
    angles.add(0.0);
    angles.add(M_PI / 4);
    ExtrusionSurface twisted(section(SQUARE, 5), path(twoPoints, 2), java::ArrayList<Vector2Dd>(), axes, angles,
        false, true, true, true, true, 0);
    RayHit hit;

    // Action
    const double t = firstHit(twisted, Ray::fromAffine(Vector3Dd(5, 2.5, 0), Vector3Dd(0, -1, 0)), &hit);
    const double past = firstHit(twisted, Ray::fromAffine(Vector3Dd(1.4, 2.5, 0), Vector3Dd(0, -1, 0)), &hit);

    // Assert
    EXPECT_EQ(-1.0, t);
    EXPECT_NEAR(0.5, past, TOLERANCE);
}

TEST(ExtrusionSurfaceTest, AClosedRingExportsASolidUsableInCsg) {
    // 1. Arrange
    const double diamond[5][2] = { {0.3, 0}, {0, -0.3}, {-0.3, 0}, {0, 0.3}, {0.3, 0} };
    double octagon[9][3];
    for ( int i = 0; i < 9; i++ ) {
        octagon[i][0] = 2 * std::cos(i * M_PI / 4);
        octagon[i][1] = 0;
        octagon[i][2] = 2 * std::sin(i * M_PI / 4);
    }
    octagon[8][0] = octagon[0][0];
    octagon[8][2] = octagon[0][2];
    ExtrusionSurface ring(section(diamond, 5), path(octagon, 9), java::ArrayList<Vector2Dd>(),
        java::ArrayList<Vector3Dd>(), java::ArrayList<double>(), false, false, true, true, true, 0);
    // Pappus (the area of the diamond times the length of the octagon), but
    // each cross section is in the plane bisecting a corner, not stretched:
    // across each segment it is narrower by cos(pi / 8) in the plane of the ring
    const double volume = 0.18 * 8 * 4 * std::sin(M_PI / 8) * std::cos(M_PI / 8);

    // Action
    PolyhedralBoundedSolid* solid = ring.exportToPolyhedralBoundedSolid();

    // Assert
    ASSERT_NE(nullptr, solid);
    EXPECT_TRUE(PolyhedralBoundedSolidValidationEngine::validateIntermediate(solid, false));
    PolyhedralBoundedSolidTopologySummary summary = PolyhedralBoundedSolidTopologySummary::from(solid);
    EXPECT_EQ(1, summary.getShellCount());
    // 8 x 4 quadrilaterals as triangles, on 8 x 4 vertices (a torus)
    EXPECT_EQ(64, summary.getFaceCount());
    EXPECT_EQ(32, summary.getVertexCount());
    EXPECT_NEAR(volume, brepVolume(solid), 1e-9);

    // Action
    // Half of the ring is cut away by a box over x > 0
    Box half(Vector3Dd(0, -1, -3), Vector3Dd(3, 1, 3));
    PolyhedralBoundedSolid* cutter = half.exportToPolyhedralBoundedSolid();
    PolyhedralBoundedSolid* difference = PolyhedralBoundedSolidModeler::setOp(solid, cutter,
        PolyhedralBoundedSolidModeler::SUBTRACT, false, true, false);

    // Assert
    ASSERT_NE(nullptr, difference);
    EXPECT_NEAR(volume / 2, brepVolume(difference), 1e-6);
    delete difference;
    delete cutter;
    delete solid;
}

TEST(ExtrusionSurfaceTest, CapsOfAClosedSpineCancelOutInTheBrep) {
    // 1. Arrange
    // As NIST's PROTO tests: a ring with the default caps, both on the joint
    const double diamond[5][2] = { {0.3, 0}, {0, -0.3}, {-0.3, 0}, {0, 0.3}, {0.3, 0} };
    double square[5][3] = { {2, 0, 0}, {0, 0, 2}, {-2, 0, 0}, {0, 0, -2}, {2, 0, 0} };
    ExtrusionSurface ring(section(diamond, 5), path(square, 5), java::ArrayList<Vector2Dd>(),
        java::ArrayList<Vector3Dd>(), java::ArrayList<double>(), true, true, true, true, true, 0);
    RayHit hit;

    // Action
    PolyhedralBoundedSolid* solid = ring.exportToPolyhedralBoundedSolid();

    // Assert
    // The surface keeps its caps: 4 x 4 quadrilaterals as triangles, and 2 caps
    EXPECT_EQ(34, ring.getPolygonCount());
    ASSERT_NE(nullptr, solid);
    EXPECT_TRUE(PolyhedralBoundedSolidValidationEngine::validateIntermediate(solid, false));
    EXPECT_EQ(32, solid->getPolygonsList().size());
    EXPECT_GT(brepVolume(solid), 0);
    delete solid;
}

TEST(ExtrusionSurfaceTest, AnOpenTubeExportsALamina) {
    // 1. Arrange
    ExtrusionSurface tube = defaultExtrusion(false);

    // Action
    PolyhedralBoundedSolid* solid = tube.exportToPolyhedralBoundedSolid();

    // Assert
    ASSERT_NE(nullptr, solid);
    EXPECT_TRUE(PolyhedralBoundedSolidValidationEngine::validateIntermediate(solid, false));
    EXPECT_EQ(16, solid->getPolygonsList().size());
    EXPECT_NEAR(0.0, brepVolume(solid), TOLERANCE);
    delete solid;
}
