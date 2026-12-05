#include <cmath>
#include <gtest/gtest.h>
#include "vsdk/toolkit/environment/material/ScatteringFrame.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/environment/material/ScatteringComponent.h"
#include "vsdk/toolkit/environment/material/PhongLobe.h"

// Directions leave the surface (`in` back to the light), see PhongLobe.
// Directional functions of the Phong scattering model (plan step 2b of
// RenderPark's VITRAL alignment): conventions, normalization, sampling
// against density, roulette and component masks.

namespace {

void expectColor(double r, double g, double b, const ColorRgb &color) {
    EXPECT_DOUBLE_EQ(r, color.getR());
    EXPECT_DOUBLE_EQ(g, color.getG());
    EXPECT_DOUBLE_EQ(b, color.getB());
}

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

TEST(PhongLobeTest, NonDiffuseColorIsGlossyBelowTheSpecularThreshold) {
    // 1. Arrange
    const PhongLobe glossy(ColorRgb(0.5, 0.25, 0.125), ColorRgb(0.1, 0.2, 0.3), 249.99);

    // Action
    const ColorRgb integrated1 = glossy.integrated(ScatteringComponent::DIFFUSE);
    const ColorRgb integrated2 = glossy.integrated(ScatteringComponent::GLOSSY);
    const ColorRgb integrated3 = glossy.integrated(ScatteringComponent::SPECULAR);
    const ColorRgb integrated4 = glossy.integrated(ScatteringComponent::ALL);

    // Assert
    EXPECT_FALSE(glossy.isSpecular());
    expectColor(0.5, 0.25, 0.125, integrated1);
    expectColor(0.1, 0.2, 0.3, integrated2);
    expectColor(0.0, 0.0, 0.0, integrated3);
    expectColor(0.5 + 0.1, 0.25 + 0.2, 0.125 + 0.3, integrated4);
}

TEST(PhongLobeTest, NonDiffuseColorIsSpecularFromTheThresholdOn) {
    // 1. Arrange
    const PhongLobe specular(ColorRgb(0.5, 0.25, 0.125), ColorRgb(0.1, 0.2, 0.3), PhongLobe::LOWEST_SPECULAR_EXPONENT);

    // Action
    const ColorRgb integrated1 = specular.integrated(ScatteringComponent::GLOSSY);
    const ColorRgb integrated2 = specular.integrated(ScatteringComponent::SPECULAR);
    const ColorRgb integrated3 = specular.integrated(ScatteringComponent::NONE);

    // Assert
    EXPECT_TRUE(specular.isSpecular());
    expectColor(0.0, 0.0, 0.0, integrated1);
    expectColor(0.1, 0.2, 0.3, integrated2);
    expectColor(0.0, 0.0, 0.0, integrated3);
}

TEST(PhongLobeTest, PureDiffuseEvaluatesToKdOverPiAndReflectsKd) {
    // 1. Arrange
    const PhongLobe lobe(ColorRgb(0.6, 0.3, 0.15), ColorRgb(0.0, 0.0, 0.0), 0.0);
    const Vector3Dd in = unit(0.2, 0.1, 1.0);
    // Integrated reflectance: E[f cos / p] over cosine samples
    const ScatteringFrame frame(UP);
    double sum = 0.0;
    const unsigned int n = 4096;

    // Action
    const ColorRgb above = lobe.reflectionEvaluate(in, unit(0.5, 0.5, 0.7), UP, ScatteringComponent::ALL);
    const ColorRgb below = lobe.reflectionEvaluate(in, unit(0.5, 0.5, -0.7), UP, ScatteringComponent::ALL);
    for ( unsigned int i = 0; i < n; i++ ) {
        double density;
        const Vector3Dd out = frame.sampleCosine((i + 0.5) / n, radicalInverse(i), &density);
        sum += lobe.reflectionEvaluate(in, out, UP, ScatteringComponent::ALL).getR()
            * scatteringArithmetic::dot(out, UP) / density;
    }

    // Assert
    EXPECT_NEAR(0.6 / M_PI, above.getR(), 1e-12);
    EXPECT_EQ(0.0, below.getR());
    EXPECT_NEAR(0.6, sum / n, 1e-3);
}

TEST(PhongLobeTest, GlossyEvaluationAndSamplingUseTheirOwnNormalizations) {
    // 1. Arrange
    // Evaluation peaks at Ks (Ns + 2) / (2 pi); the sampled density at (Ns + 1) / (2 pi)
    const double ns = 20.0;
    const PhongLobe lobe(ColorRgb(0.0, 0.0, 0.0), ColorRgb(0.5, 0.5, 0.5), ns);
    const Vector3Dd in = UP;
    double density;
    double survival;
    // The density integrates to 1 over the hemisphere (cosine-sampled estimate)
    const ScatteringFrame frame(UP);
    double integral = 0.0;
    const unsigned int n = 1 << 16;

    // Action
    const ColorRgb peak = lobe.reflectionEvaluate(in, UP, UP, ScatteringComponent::GLOSSY);
    lobe.reflectionDensity(in, UP, UP, ScatteringComponent::GLOSSY, &density, &survival);

    // Assert
    EXPECT_NEAR(0.5 * (ns + 2.0) / (2.0 * M_PI), peak.getR(), 1e-5);
    EXPECT_NEAR((ns + 1.0) / (2.0 * M_PI), density, 1e-4);
    EXPECT_NEAR(0.5, survival, 1e-7);

    // Action
    for ( unsigned int i = 0; i < n; i++ ) {
        double cosineDensity;
        const Vector3Dd out = frame.sampleCosine((i + 0.5) / n, radicalInverse(i), &cosineDensity);
        lobe.reflectionDensity(in, out, UP, ScatteringComponent::GLOSSY, &density, &survival);
        integral += density / cosineDensity;
    }

    // Assert
    EXPECT_NEAR(1.0, integral / n, 2e-2);
}

TEST(PhongLobeTest, SampledDensityMatchesTheIndependentDensity) {
    // 1. Arrange
    const PhongLobe mixture(ColorRgb(0.4, 0.3, 0.2), ColorRgb(0.2, 0.2, 0.2), 12.0);
    const Vector3Dd in = unit(0.4, -0.3, 0.8);
    int produced = 0;

    // Action / Assert
    for ( unsigned int i = 0; i < 512; i++ ) {
        double sampled;
        const Vector3Dd out = mixture.reflectionSample(
            in, UP, false, ScatteringComponent::ALL, (i + 0.5) / 512.0, radicalInverse(i), &sampled);
        if ( sampled == 0.0 ) {
            continue;
        }
        produced++;
        double density;
        double survival;
        mixture.reflectionDensity(in, out, UP, ScatteringComponent::ALL, &density, &survival);
        EXPECT_NEAR(sampled, density, 1e-4 * (1.0 + density));
    }

    // Assert
    EXPECT_GT(produced, 400);
}

TEST(PhongLobeTest, RouletteAbsorbsAndDisabledComponentsSampleNothing) {
    // 1. Arrange
    const PhongLobe lobe(ColorRgb(0.3, 0.3, 0.3), ColorRgb(0.0, 0.0, 0.0), 0.0);
    const Vector3Dd in = UP;
    double density;
    // Zero power lobe
    const PhongLobe black(ColorRgb(0.0, 0.0, 0.0), ColorRgb(0.0, 0.0, 0.0), 0.0);

    // Action
    // Survival probability 0.3: a first variate above it is absorbed
    lobe.reflectionSample(in, UP, true, ScatteringComponent::ALL, 0.5, 0.5, &density);

    // Assert
    EXPECT_EQ(0.0, density);

    // Action
    // Below it the direction survives and the density is not divided by the survival
    const Vector3Dd out = lobe.reflectionSample(in, UP, true, ScatteringComponent::ALL, 0.15, 0.5, &density);
    const double dot = scatteringArithmetic::dot(out, UP);

    // Assert
    EXPECT_NEAR(0.3 * dot / M_PI, density, 1e-6);

    // Action
    // Requested component absent: nothing scattered
    lobe.reflectionSample(in, UP, false, ScatteringComponent::GLOSSY, 0.1, 0.5, &density);

    // Assert
    EXPECT_EQ(0.0, density);

    // Action
    black.reflectionSample(in, UP, false, ScatteringComponent::ALL, 0.1, 0.5, &density);

    // Assert
    EXPECT_EQ(0.0, density);
}

TEST(PhongLobeTest, DiffuseTransmissionCrossesTheSurface) {
    // 1. Arrange
    const PhongLobe lobe(ColorRgb(0.5, 0.5, 0.5), ColorRgb(0.0, 0.0, 0.0), 0.0);
    const Vector3Dd in = UP;
    double density;
    double independent;
    double survival;

    // Action
    const ColorRgb transmitted1 = lobe.transmissionEvaluate(1.0, 1.5, in, unit(0.1, 0.0, -1.0), UP,
        ScatteringComponent::ALL);
    const ColorRgb transmitted2 = lobe.transmissionEvaluate(1.0, 1.5, in, unit(0.1, 0.0, 1.0), UP,
        ScatteringComponent::ALL);
    const Vector3Dd out = lobe.transmissionSample(1.0, 1.5, in, UP, false, ScatteringComponent::ALL, 0.3, 0.6, &density);
    const double dot = scatteringArithmetic::dot(out, UP);
    lobe.transmissionDensity(1.0, 1.5, in, out, UP, ScatteringComponent::ALL, &independent, &survival);

    // Assert
    EXPECT_NEAR(0.5 / M_PI, transmitted1.getR(), 1e-12);
    EXPECT_EQ(0.0, transmitted2.getR());
    EXPECT_LT(dot, 0.0);
    EXPECT_NEAR(density, -independent, 1e-6);
    // RenderPark's diffuse transmission density is negative
}
