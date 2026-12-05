#include <gtest/gtest.h>
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/Geometry.h"
#include "vsdk/toolkit/environment/geometry/volume/Box.h"
#include "vsdk/toolkit/environment/geometry/volume/Cone.h"

/*
Exercises the classification of points against boxes (centered at the
origin) and cones (axis along Z, base at z = 0), as used by the voxelization
of solids. C++ counterpart of Java's `BoxConeContainmentTest`.
*/
namespace {
const double TOLERANCE = 0.01;
}

TEST(BoxConeContainmentTest, BoxPointsInsideLimitAndOutsideAreDistinguished) {
    // 1. Arrange
    Box box(2, 4, 6);

    // Action
    const int containment1 = box.doContainmentTest(Vector3Dd(0.5, -1.5, 2.5), TOLERANCE);
    const int containment2 = box.doContainmentTest(Vector3Dd(1.0, 0, 0), TOLERANCE);
    const int containment3 = box.doContainmentTest(Vector3Dd(0, -2.005, 0), TOLERANCE);
    const int containment4 = box.doContainmentTest(Vector3Dd(0, 0, 3.1), TOLERANCE);
    const int containment5 = box.doContainmentTest(Vector3Dd(1.5, 0, 0), TOLERANCE);

    // Assert
    EXPECT_EQ(containment1, Geometry::INSIDE);
    EXPECT_EQ(containment2, Geometry::LIMIT);
    EXPECT_EQ(containment3, Geometry::LIMIT);
    EXPECT_EQ(containment4, Geometry::OUTSIDE);
    EXPECT_EQ(containment5, Geometry::OUTSIDE);
}

TEST(BoxConeContainmentTest, ConePointsRespectSideAndCaps) {
    // 1. Arrange
    // Radius 1 at z = 0, apex at z = 2
    Cone cone(1, 0, 2);

    // Action
    const int containment1 = cone.doContainmentTest(Vector3Dd(0, 0, 1), TOLERANCE);
    // At z = 1 the radius is 0.5
    const int containment2 = cone.doContainmentTest(Vector3Dd(0.45, 0, 1), TOLERANCE);
    const int containment3 = cone.doContainmentTest(Vector3Dd(0.6, 0, 1), TOLERANCE);
    const int containment4 = cone.doContainmentTest(Vector3Dd(0, 0.5, 1), TOLERANCE);
    const int containment5 = cone.doContainmentTest(Vector3Dd(0.2, 0, 0), TOLERANCE);
    const int containment6 = cone.doContainmentTest(Vector3Dd(0, 0, -0.5), TOLERANCE);
    const int containment7 = cone.doContainmentTest(Vector3Dd(0, 0, 2.5), TOLERANCE);

    // Assert
    EXPECT_EQ(containment1, Geometry::INSIDE);
    EXPECT_EQ(containment2, Geometry::INSIDE);
    EXPECT_EQ(containment3, Geometry::OUTSIDE);
    EXPECT_EQ(containment4, Geometry::LIMIT);
    EXPECT_EQ(containment5, Geometry::LIMIT);
    EXPECT_EQ(containment6, Geometry::OUTSIDE);
    EXPECT_EQ(containment7, Geometry::OUTSIDE);
}

TEST(BoxConeContainmentTest, CylinderBehavesAsAStraightTube) {
    // 1. Arrange
    Cone cylinder(1, 1, 2);

    // Action
    const int containment1 = cylinder.doContainmentTest(Vector3Dd(0.9, 0, 1.9), TOLERANCE);
    const int containment2 = cylinder.doContainmentTest(Vector3Dd(0, 1.0, 1), TOLERANCE);
    const int containment3 = cylinder.doContainmentTest(Vector3Dd(0.8, 0.8, 1), TOLERANCE);

    // Assert
    EXPECT_EQ(containment1, Geometry::INSIDE);
    EXPECT_EQ(containment2, Geometry::LIMIT);
    EXPECT_EQ(containment3, Geometry::OUTSIDE);
}
