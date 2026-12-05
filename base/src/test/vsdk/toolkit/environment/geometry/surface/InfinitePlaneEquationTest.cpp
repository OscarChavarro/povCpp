#include <cmath>
#include <gtest/gtest.h>
#include "vsdk/toolkit/environment/geometry/surface/InfinitePlane.h"

// Operations based on the equation ax + by + cz + d = 0, also when the normal
// (a, b, c) is not unitary.
static const double EPSILON = 1.0e-9;

static void expectNear(const Vector3Dd &actual, const Vector3Dd &expected) {
    EXPECT_NEAR(0.0, actual.subtract(expected).length(), EPSILON);
}

TEST(InfinitePlaneEquationTest, ProjectsAndMirrorsPointsForAnyScale) {
    const double scales[] = {1.0, 4.0, 0.1};
    for ( int i = 0; i < 3; i++ ) {
        // 1. Arrange
        // The plane 2x + y + 2z = 9, at distance 3 from the origin
        const double s = scales[i];
        InfinitePlane plane(2*s, s, 2*s, -9*s);
        const Vector3Dd p(5, 1, 6);

        // Action
        const Vector3Dd projected = plane.projectPoint(p);
        const Vector3Dd mirrored = plane.mirrorPoint(p);
        const Vector3Dd origin = plane.projectPoint(Vector3Dd(0, 0, 0));

        // Assert
        EXPECT_NEAR(0.0, plane.pointDistance(projected), EPSILON);
        expectNear(mirrored, projected.add(projected).subtract(p));
        expectNear(p.subtract(projected).crossProduct(Vector3Dd(2, 1, 2)), Vector3Dd(0, 0, 0));
        expectNear(origin, Vector3Dd(2, 1, 2));
    }
}

TEST(InfinitePlaneEquationTest, ContainsThePointItIsSetFrom) {
    // 1. Arrange
    InfinitePlane plane(1, 0, 0, 0);
    const Vector3Dd p(3, 4, 5);

    // Action
    plane.setFromPointNormal(p, Vector3Dd(0, 0, 10));

    // Assert
    EXPECT_NEAR(0.0, plane.pointDistance(p), EPSILON);
    expectNear(plane.getNormal(), Vector3Dd(0, 0, 1));
    EXPECT_NEAR(-5.0, plane.getD(), EPSILON);
}
