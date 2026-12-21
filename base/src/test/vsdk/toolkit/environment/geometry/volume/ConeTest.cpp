#include <cmath>
#include <gtest/gtest.h>
#include "vsdk/toolkit/environment/geometry/volume/Cone.h"
#include "vsdk/toolkit/environment/geometry/Geometry.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"

// Intersection of rays with cylinders, cones and truncated cones, and their
// boundary representations.
static const double EPSILON = 1.0e-9;
static const double PI = 3.14159265358979323846;

// Bottom and top radii
static const int CASES = 5;
static const double RADII[CASES][2] = {{2, 1}, {1, 2}, {2, 0}, {0, 2}, {1.5, 1.5}};

static void expectNear(const Vector3Dd &actual, const Vector3Dd &expected) {
    EXPECT_NEAR(0.0, actual.subtract(expected).length(), EPSILON);
}

// Pseudorandom number from 0 to 1, the same in every platform.
static double nextRandom(long &seed) {
    seed = (seed * 16807L) % 65521L;
    return (double)seed / 65521.0;
}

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

TEST(ConeTest, HitsTheSideWithTheNormalOfTheSide) {
    for ( int i = 0; i < CASES; i++ ) {
        // 1. Arrange
        // At half height the radius is the mean of both
        const double bottom = RADII[i][0], top = RADII[i][1];
        Cone cone(bottom, top, 2);
        RayHit hit;

        // Action
        const bool hasHit = cone.doIntersectionFirstHit(
            Ray(Vector3Dd(5, 0, 1), Vector3Dd(-1, 0, 0)), &hit);

        // Assert
        EXPECT_TRUE(hasHit);
        expectNear(hit.point, Vector3Dd((bottom + top) / 2, 0, 1));
        expectNear(hit.normal, Vector3Dd(2, 0, bottom - top).normalized());
    }
}

TEST(ConeTest, NormalsOfTheCapsPointOutwards) {
    // 1. Arrange
    Cone cylinder(1.5, 1.5, 2);
    RayHit fromBelow;
    RayHit fromAbove;

    // Action
    cylinder.doIntersectionFirstHit(Ray(Vector3Dd(0.5, 0, -3), Vector3Dd(0, 0, 1)), &fromBelow);
    cylinder.doIntersectionFirstHit(Ray(Vector3Dd(0.5, 0, 6), Vector3Dd(0, 0, -1)), &fromAbove);

    // Assert
    expectNear(fromBelow.point, Vector3Dd(0.5, 0, 0));
    expectNear(fromBelow.normal, Vector3Dd(0, 0, -1));
    expectNear(fromAbove.point, Vector3Dd(0.5, 0, 2));
    expectNear(fromAbove.normal, Vector3Dd(0, 0, 1));
}

TEST(ConeTest, HitsTheSideOppositeToAParallelRay) {
    // 1. Arrange
    // The direction of the line from (1, 0, 0) to the apex (0, 0, 1)
    Cone cone(1, 0, 1);
    RayHit hit;

    // Action
    const bool hasHit = cone.doIntersectionFirstHit(
        Ray(Vector3Dd(0, 0, 0.5), Vector3Dd(-1, 0, 1).normalized()), &hit);

    // Assert
    EXPECT_TRUE(hasHit);
    expectNear(hit.point, Vector3Dd(-0.25, 0, 0.75));
}

TEST(ConeTest, RejectsInvalidSizes) {
    // 1. Arrange
    Cone flat(1, 1, 0);
    Cone negative(-1, 1, 1);
    const Ray ray(Vector3Dd(5, 0, 0.1), Vector3Dd(-1, 0, 0));
    RayHit hit;

    // Action
    const bool hitsFlat = flat.doIntersectionFirstHit(ray, &hit);
    const bool hitsNegative = negative.doIntersectionFirstHit(ray, &hit);

    // Assert
    EXPECT_FALSE(hitsFlat);
    EXPECT_FALSE(hitsNegative);
}

TEST(ConeTest, HitsAgreeWithTheContainment) {
    long seed = 77;
    for ( int i = 0; i < 1000; i++ ) {
        // 1. Arrange
        Cone cone(RADII[i % CASES][0], RADII[i % CASES][1], 2);
        const double ox = nextRandom(seed), oy = nextRandom(seed), oz = nextRandom(seed);
        const double tx = nextRandom(seed), ty = nextRandom(seed), tz = nextRandom(seed);
        const Vector3Dd origin(8*ox - 4, 8*oy - 4, 8*oz - 3);
        const Vector3Dd target(4*tx - 2, 4*ty - 2, 2*tz);
        const Ray ray(origin, target.subtract(origin));
        const bool inside = cone.doContainmentTest(origin, EPSILON) == Geometry::INSIDE;
        RayHit hit;
        RayHit distanceHit(RayHit::DETAIL_NONE, false);

        // Action
        const bool hasHit = cone.doIntersectionFirstHit(ray, &hit);
        const bool hasDistance = cone.doIntersectionFirstHit(ray, &distanceHit);

        // Assert
        EXPECT_EQ(hasHit, hasDistance);
        if ( inside || cone.doContainmentTest(target, EPSILON) == Geometry::INSIDE ) {
            EXPECT_TRUE(hasHit);
        }
        if ( !hasHit ) continue;
        const double t = hit.getRay()->getT();
        EXPECT_NEAR(t, distanceHit.getHitDistance(), EPSILON);
        EXPECT_EQ((int)Geometry::LIMIT, cone.doContainmentTest(hit.point, 1.0e-6));
        EXPECT_EQ(inside, (bool)(hit.normal.dotProduct(ray.getDirection()) > 0));
    }
}

TEST(ConeTest, ExportsTheVolumeOfTheCone) {
    for ( int i = 0; i < 2*CASES; i++ ) {
        // 1. Arrange
        const double bottom = RADII[i % CASES][0], top = RADII[i % CASES][1];
        Cone cone(bottom, top, 3);
        const double volume = PI*(bottom*bottom + bottom*top + top*top);
        double maximumZ;

        // Action
        PolyhedralBoundedSolid *solid = cone.exportToPolyhedralBoundedSolid(60, i < CASES ? 1 : 3);

        // Assert
        EXPECT_TRUE(PolyhedralBoundedSolidValidationEngine::validateIntermediate(solid, false));
        EXPECT_NEAR(volume, brepVolume(solid, &maximumZ), 0.01*volume);
        EXPECT_NEAR(3.0, maximumZ, EPSILON);
        delete solid;
    }
}

TEST(ConeTest, ExportsTheOpenSideWithTheApexBelow) {
    // 1. Arrange
    Cone cone(0, 2, 3);
    double maximumZ;

    // Action
    PolyhedralBoundedSolid *solid = cone.exportToPolyhedralBoundedSolid(12, 1, false);

    // Assert
    EXPECT_EQ(24, (int)solid->getPolygonsList().size());
    EXPECT_NEAR(0.0, brepVolume(solid, &maximumZ), EPSILON);
    EXPECT_NEAR(3.0, maximumZ, EPSILON);
    delete solid;
}
