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
