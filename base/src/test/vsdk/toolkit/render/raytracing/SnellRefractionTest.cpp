#include <cmath>
#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/render/raytracing/SnellRefraction.h"

TEST(SnellRefractionTest, given_normalIncidence_when_refracting_then_directionIsUnchanged) {
    // 1. Arrange
    Vector3Dd out;

    // Action
    const bool refracted =
        SnellRefraction::refract(Vector3Dd(0, 0, 1), Vector3Dd(0, 0, 1), 1.0 / 1.5, &out);

    // Assert
    ASSERT_TRUE(refracted);
    EXPECT_NEAR(0.0, out.x(), 1e-12);
    EXPECT_NEAR(0.0, out.y(), 1e-12);
    EXPECT_NEAR(-1.0, out.z(), 1e-12);
}

TEST(SnellRefractionTest, given_obliqueRayIntoGlass_when_refracting_then_snellLawHolds) {
    // 1. Arrange
    double s = std::sqrt(0.5);
    Vector3Dd out;

    // Action
    // Incoming ray travels along (1, 0, -1); it comes from air into glass.
    const bool refracted =
        SnellRefraction::refract(Vector3Dd(-s, 0, s), Vector3Dd(0, 0, 1), 1.0 / 1.5, &out);

    // Assert
    ASSERT_TRUE(refracted);
    EXPECT_NEAR(1.0, out.length(), 1e-12);
    // n1 sin(theta1) == n2 sin(theta2)
    EXPECT_NEAR(1.0 * s, 1.5 * out.x(), 1e-12);
    EXPECT_LT(out.z(), 0.0);
}

TEST(SnellRefractionTest, given_rayBeyondCriticalAngle_when_refracting_then_totalInternalReflection) {
    // 1. Arrange
    // Glass to air (eta 1.5): the critical angle is about 41.8 degrees.
    double angle = 60.0 * M_PI / 180.0;
    Vector3Dd towardViewer(-std::sin(angle), 0, std::cos(angle));
    Vector3Dd out(7, 7, 7);

    // Action
    const bool refracted = SnellRefraction::refract(towardViewer, Vector3Dd(0, 0, 1), 1.5, &out);
    Vector3Dd mirror = SnellRefraction::reflect(towardViewer, Vector3Dd(0, 0, 1));

    // Assert
    EXPECT_FALSE(refracted);
    EXPECT_DOUBLE_EQ(7.0, out.x());
    EXPECT_NEAR(std::sin(angle), mirror.x(), 1e-12);
    EXPECT_NEAR(std::cos(angle), mirror.z(), 1e-12);
}
