#include <cmath>
#include <gtest/gtest.h>
#include "vsdk/toolkit/common/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/environment/material/PhongMaterial.h"
#include "vsdk/toolkit/environment/material/ScatteringFrame.h"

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

SurfaceShadingPoint pointWithNormal(const Vector3Dd &normal) {
    return SurfaceShadingPoint(normal, true, Vector3Dd(), false);
}

}

TEST(PhongMaterialTest, ScatteredPowerAddsReflectionAndTransmissionByComponent) {
    // 1. Arrange
    const PhongMaterial material(
        "glass",
        new PhongLobe(ColorRgb(0.5, 0.5, 0.5), ColorRgb(0.25, 0.25, 0.25), 10.0),
        new PhongLobe(ColorRgb(0.125, 0.0, 0.0), ColorRgb(0.0, 0.0, 0.0625), 300.0),
        nullptr,
        nullptr,
        true);

    // Action
    const ColorRgb scatteredPower1 =
        material.scatteredPower(ScatteringComponent::REFLECTION_DIFFUSE, nullptr);
    const ColorRgb scatteredPower2 =
        material.scatteredPower(ScatteringComponent::REFLECTION_DIFFUSE | ScatteringComponent::TRANSMISSION_DIFFUSE, nullptr);
    const ColorRgb scatteredPower3 =
        material.scatteredPower(ScatteringComponent::TRANSMISSION_SPECULAR, nullptr);
    const ColorRgb emittance = material.emittance(ScatteringComponent::ALL);

    // Assert
    expectColor(0.5, 0.5, 0.5, scatteredPower1);
    expectColor(0.5 + 0.125, 0.5, 0.5, scatteredPower2);
    expectColor(0.0, 0.0, 0.0625, scatteredPower3);
    expectColor(0.0, 0.0, 0.0, emittance);
    EXPECT_FALSE(material.hasEmission());
    EXPECT_TRUE(material.isSided());
    EXPECT_STREQ("glass", material.getName());
}

TEST(PhongMaterialTest, TextureReplacesTheDiffuseReflection) {
    // 1. Arrange
    const unsigned char texel[3] = {255, 0, 51};
    const Texture texture(1, 1, 3, texel);
    const PhongMaterial material(
        "painted",
        new PhongLobe(ColorRgb(0.5, 0.5, 0.5), ColorRgb(0.25, 0.25, 0.25), 10.0),
        nullptr,
        nullptr,
        &texture,
        false);
    const Vector3Dd coordinate(0.5, 0.5, 0.0);

    // Action
    const ColorRgb textured = material.scatteredPower(ScatteringComponent::REFLECTION_DIFFUSE, &coordinate);
    const ColorRgb expected = texture.evaluateColor(0.5, 0.5);
    const ColorRgb withGlossy = material.scatteredPower(
        ScatteringComponent::REFLECTION_DIFFUSE | ScatteringComponent::REFLECTION_GLOSSY, &coordinate);
    const ColorRgb scatteredPower =
        material.scatteredPower(ScatteringComponent::REFLECTION_DIFFUSE, nullptr);

    // Assert
    expectColor(expected.getR(), expected.getG(), expected.getB(), textured);
    expectColor(expected.getR() + 0.25, expected.getG() + 0.25, expected.getB() + 0.25, withGlossy);
    expectColor(0.0, 0.0, 0.0, scatteredPower);
}

TEST(PhongMaterialTest, EmittanceAndDeepCopy) {
    // 1. Arrange
    const PhongMaterial light(
        "lamp",
        nullptr,
        nullptr,
        new PhongLobe(ColorRgb(10.0, 9.0, 8.0), ColorRgb(0.0, 0.0, 0.0), 0.0),
        nullptr,
        false);
    Material *copy = light.copy();
    const PhongMaterial *phongCopy = static_cast<const PhongMaterial *>(copy);

    // Action
    const ColorRgb emittance1 = light.emittance(ScatteringComponent::DIFFUSE);
    const ColorRgb scatteredPower =
        light.scatteredPower(ScatteringComponent::REFLECTION_DIFFUSE, nullptr);
    const ColorRgb emittance2 = phongCopy->emittance(ScatteringComponent::DIFFUSE);

    // Assert
    expectColor(10.0, 9.0, 8.0, emittance1);
    expectColor(0.0, 0.0, 0.0, scatteredPower);
    EXPECT_NE(light.getEmission(), phongCopy->getEmission());
    expectColor(10.0, 9.0, 8.0, emittance2);
    EXPECT_STREQ("lamp", phongCopy->getName());

    // Action
    Material* translate = copy->translate(nullptr);

    // Assert
    EXPECT_EQ(copy, translate);
    delete copy;
}

TEST(PhongMaterialTest, SampledScatteringDensityMatchesScatteringDensity) {
    // 1. Arrange
    const PhongMaterial glass(
        "glass",
        new PhongLobe(ColorRgb(0.3, 0.3, 0.3), ColorRgb(0.2, 0.2, 0.2), 30.0),
        new PhongLobe(ColorRgb(0.0, 0.0, 0.0), ColorRgb(0.4, 0.4, 0.4), 30.0),
        nullptr, nullptr, false, 1.5, 0.0);
    const PhongMaterial air("air", nullptr, nullptr, nullptr, nullptr, false);
    const Vector3Dd in = unit(0.3, 0.2, 0.9);
    const int all = ScatteringComponent::REFLECTION_DIFFUSE | ScatteringComponent::REFLECTION_GLOSSY
        | ScatteringComponent::TRANSMISSION_GLOSSY;
    int produced = 0;

    // Action
    const SurfaceShadingPoint point = pointWithNormal(UP);

    // Assert
    EXPECT_FLOAT_EQ(1.5, glass.getRefractionIndex());
    EXPECT_FLOAT_EQ(1.0, air.getRefractionIndex());

    // Action / Assert
    for ( unsigned int i = 0; i < 512; i++ ) {
        double sampled;
        const Vector3Dd out = glass.scatteringSample(
            point, &air, &glass, in, false, all, (i + 0.5) / 512.0, radicalInverse(i), &sampled);
        if ( sampled == 0.0 ) {
            continue;
        }
        produced++;
        double density;
        double survival;
        glass.scatteringDensity(point, &air, &glass, in, out, all, &density, &survival);
        EXPECT_NEAR(sampled, density, 1e-4 * (1.0 + density));
        EXPECT_NEAR((0.3 + 0.2 + 0.4), survival, 1e-6);
    }

    // Assert
    EXPECT_GT(produced, 300);
}

TEST(PhongMaterialTest, GeometricRefractionIndexKeepsTheNormalIncidenceReflectance) {
    // 1. Arrange
    const PhongMaterial metal(
        "metal", nullptr,
        new PhongLobe(ColorRgb(0.0, 0.0, 0.0), ColorRgb(0.4, 0.4, 0.4), 30.0),
        nullptr, nullptr, false, 2.0, 1.0);
    const PhongMaterial glass(
        "glass", nullptr,
        new PhongLobe(ColorRgb(0.0, 0.0, 0.0), ColorRgb(0.4, 0.4, 0.4), 30.0),
        nullptr, nullptr, false, 1.5, 0.0);
    const PhongMaterial opaque("opaque", nullptr, nullptr, nullptr, nullptr, false, 2.0, 1.0);

    // Action
    const double metalIndex = metal.getGeometricRefractionIndex();
    const double glassIndex = glass.getGeometricRefractionIndex();
    const double opaqueIndex = opaque.getGeometricRefractionIndex();

    // Assert: |n - 1|^2 / |n + 1|^2 = 2 / 10 for n = 2 + i
    const double root = std::sqrt(0.2);
    EXPECT_DOUBLE_EQ((1.0 + root) / (1.0 - root), metalIndex);
    const double reflectance = (metalIndex - 1.0) * (metalIndex - 1.0) / ((metalIndex + 1.0) * (metalIndex + 1.0));
    EXPECT_NEAR(0.2, reflectance, 1e-12);
    EXPECT_NEAR(1.5, glassIndex, 1e-12);
    EXPECT_DOUBLE_EQ(1.0, opaqueIndex);
}

TEST(PhongMaterialTest, ComponentsSumToTheWholeEvaluation) {
    // 1. Arrange
    const PhongMaterial material(
        "plastic",
        new PhongLobe(ColorRgb(0.5, 0.4, 0.3), ColorRgb(0.2, 0.2, 0.2), 8.0),
        nullptr, nullptr, nullptr, false);
    const SurfaceShadingPoint point = pointWithNormal(UP);
    const Vector3Dd in = unit(0.2, 0.0, 1.0);
    const Vector3Dd out = unit(0.25, 0.05, 1.0);
    ColorRgb parts[6];

    // Action
    const ColorRgb sum = material.scatteringEvaluateComponents(
        point, nullptr, nullptr, in, out, ScatteringComponent::REFLECTION_DIFFUSE | ScatteringComponent::REFLECTION_GLOSSY, parts);
    const ColorRgb whole = material.scatteringEvaluate(
        point, nullptr, nullptr, in, out, ScatteringComponent::REFLECTION_DIFFUSE | ScatteringComponent::REFLECTION_GLOSSY);

    // Assert
    EXPECT_NEAR(whole.getR(), sum.getR(), 1e-12);
    EXPECT_NEAR(0.5 / M_PI, parts[0].getR(), 1e-12);
    EXPECT_EQ(0.0, parts[2].getR());
}

TEST(PhongMaterialTest, DiffuseEmission) {
    // 1. Arrange
    const PhongMaterial lamp(
        "lamp", nullptr, nullptr,
        new PhongLobe(ColorRgb(10.0, 10.0, 10.0), ColorRgb(0.0, 0.0, 0.0), 0.0),
        nullptr, false);
    const SurfaceShadingPoint point = pointWithNormal(UP);
    double density;
    ColorRgb sampledRadiance;

    // Action
    const ColorRgb radiance = lamp.emissionEvaluate(&point, unit(0.0, 0.6, 0.8), ScatteringComponent::DIFFUSE, &density);

    // Assert
    EXPECT_NEAR(10.0 / M_PI, radiance.getR(), 1e-5);
    EXPECT_NEAR(0.8 / M_PI, density, 1e-6);

    // Action
    const ColorRgb emittedRadiance =
        lamp.emissionEvaluate(&point, unit(0.0, 0.6, -0.8), ScatteringComponent::DIFFUSE, &density);
    const Vector3Dd out = lamp.emissionSample(&point, ScatteringComponent::DIFFUSE, 0.25, 0.5, &sampledRadiance, &density);
    const double dot = scatteringArithmetic::dot(out, UP);

    // Assert
    EXPECT_EQ(0.0, emittedRadiance.getR());
    EXPECT_NEAR(dot / M_PI, density, 1e-6);
    EXPECT_NEAR(radiance.getR(), sampledRadiance.getR(), 1e-12);
}
