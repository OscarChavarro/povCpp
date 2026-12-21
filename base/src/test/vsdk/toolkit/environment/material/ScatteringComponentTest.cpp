#include <gtest/gtest.h>
#include "vsdk/toolkit/environment/material/ScatteringComponent.h"

TEST(ScatteringComponentTest, SplitsReflectionAndTransmissionBits) {
    // 1. Arrange
    const int both = ScatteringComponent::REFLECTION_GLOSSY | ScatteringComponent::TRANSMISSION_DIFFUSE;

    // Action
    const int reflectionComponents = ScatteringComponent::reflectionComponents(both);
    const int transmissionComponents = ScatteringComponent::transmissionComponents(both);

    // Assert
    EXPECT_EQ(ScatteringComponent::GLOSSY, reflectionComponents);
    EXPECT_EQ(ScatteringComponent::DIFFUSE, transmissionComponents);
}

TEST(ScatteringComponentTest, ScatteringMasksCoverBothLobes) {
    // 1. Arrange
    const int diffuse = ScatteringComponent::REFLECTION_DIFFUSE | ScatteringComponent::TRANSMISSION_DIFFUSE;
    const int glossy = ScatteringComponent::REFLECTION_GLOSSY | ScatteringComponent::TRANSMISSION_GLOSSY;
    const int specular = ScatteringComponent::REFLECTION_SPECULAR | ScatteringComponent::TRANSMISSION_SPECULAR;

    // Action
    const int all = ScatteringComponent::SCATTERING_ALL;

    // Assert
    EXPECT_EQ(diffuse, ScatteringComponent::SCATTERING_DIFFUSE);
    EXPECT_EQ(glossy, ScatteringComponent::SCATTERING_GLOSSY);
    EXPECT_EQ(specular, ScatteringComponent::SCATTERING_SPECULAR);
    EXPECT_EQ((1 << ScatteringComponent::SCATTERING_COMPONENTS) - 1, all);
    EXPECT_EQ(ScatteringComponent::ALL, ScatteringComponent::reflectionComponents(all));
    EXPECT_EQ(ScatteringComponent::ALL, ScatteringComponent::transmissionComponents(all));
}
