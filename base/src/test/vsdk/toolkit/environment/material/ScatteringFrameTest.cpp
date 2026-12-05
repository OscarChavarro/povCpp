#include <cmath>
#include <gtest/gtest.h>
#include "vsdk/toolkit/environment/material/ScatteringFrame.h"

// Directions leave the surface (`in` back to the light), see PhongLobe.
// Directional functions of the Phong scattering model (plan step 2b of
// RenderPark's VITRAL alignment): conventions, normalization, sampling
// against density, roulette and component masks.

namespace {

const Vector3Dd UP(0.0, 0.0, 1.0);

// A deterministic low-discrepancy pair: Hammersley points
double radicalInverse(unsigned int i) {
    double inverse = 0.0;
    double base = 0.5;
    while ( i != 0 ) {
        if ( i & 1U ) {
            inverse += base;
        }
        base *= 0.5;
        i >>= 1;
    }
    return inverse;
}

Vector3Dd unit(double x, double y, double z) {
    return scatteringArithmetic::normalize(Vector3Dd(x, y, z), 1e-6);
}

}

TEST(ScatteringFrameTest, IsOrthonormalAndSamplesTheUpperHemisphere) {
    // 1. Arrange
    const Vector3Dd axis = unit(0.3, -0.5, 0.8);
    const ScatteringFrame frame(axis);

    // Action
    const double dot1 = scatteringArithmetic::dot(frame.getX(), frame.getZ());
    const double dot2 = scatteringArithmetic::dot(frame.getY(), frame.getZ());
    const double dot3 = scatteringArithmetic::dot(frame.getX(), frame.getY());
    const double dot4 = scatteringArithmetic::dot(frame.getX(), frame.getX());

    // Assert
    EXPECT_NEAR(0.0, dot1, 1e-6);
    EXPECT_NEAR(0.0, dot2, 1e-6);
    EXPECT_NEAR(0.0, dot3, 1e-6);
    EXPECT_NEAR(1.0, dot4, 1e-6);

    // Action / Assert
    for ( unsigned int i = 0; i < 256; i++ ) {
        double density;
        const Vector3Dd d = frame.sampleCosine((i + 0.5) / 256.0, radicalInverse(i), &density);
        const double cosTheta = scatteringArithmetic::dot(d, axis);
        EXPECT_GE(cosTheta, -1e-6);
        EXPECT_NEAR(cosTheta / M_PI, density, 1e-6);
    }
}

TEST(ScatteringFrameTest, IdealDirections) {
    // 1. Arrange
    const Vector3Dd in = unit(1.0, 0.0, -1.0);
    bool totalInternalReflection = true;
    // Grazing ray from glass to air: total internal reflection
    const Vector3Dd grazing = unit(1.0, 0.0, -0.2);

    // Action
    const Vector3Dd mirror = ScatteringFrame::idealReflection(in, UP);
    // Same index on both sides: the ray goes straight on
    const Vector3Dd through = ScatteringFrame::idealRefraction(in, UP, 1.5, 1.5, &totalInternalReflection);

    // Assert
    EXPECT_NEAR(std::sqrt(0.5), mirror.x(), 1e-6);
    EXPECT_NEAR(std::sqrt(0.5), mirror.z(), 1e-6);
    EXPECT_FALSE(totalInternalReflection);
    EXPECT_NEAR(in.x(), through.x(), 1e-6);
    EXPECT_NEAR(in.z(), through.z(), 1e-6);

    // Action
    ScatteringFrame::idealRefraction(grazing, UP, 1.5, 1.0, &totalInternalReflection);

    // Assert
    EXPECT_TRUE(totalInternalReflection);
}
