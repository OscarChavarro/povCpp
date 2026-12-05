#include <gtest/gtest.h>
#include "vsdk/toolkit/environment/material/Texture.h"

TEST(TextureTest, KeepsAConstantLevel) {
    // 1. Arrange
    const unsigned char data[6] = {255, 255, 255, 255, 255, 255};
    const Texture texture(3, 2, 1, data);

    for ( double t = 0.05; t < 1.0; t += 0.1 ) {
        // Action
        const ColorRgb color = texture.evaluateColor(t, 1.0 - t * t);

        // Assert
        EXPECT_NEAR(1.0, color.getR(), 1e-12);
        EXPECT_NEAR(1.0, color.getG(), 1e-12);
        EXPECT_NEAR(1.0, color.getB(), 1e-12);
    }
}

// The fractional part of -1e-18 is rounded to 1, the place of the first texel
TEST(TextureTest, TakesTheFirstTexelAtTinyNegativeCoordinates) {
    // 1. Arrange
    unsigned char data[25];
    int i;
    for ( i = 0; i < 25; i++ ) {
        data[i] = (unsigned char)(200 - 5 * i);
    }

    for ( int size = 1; size <= 5; size++ ) {
        const Texture texture(size, size, 1, data);

        // Action
        const ColorRgb expected = texture.evaluateColor(0, 0);
        const ColorRgb color = texture.evaluateColor(-1e-18, -1e-18);

        // Assert
        EXPECT_GT(expected.getR(), 0.0);
        EXPECT_NEAR(expected.getR(), color.getR(), 1e-12);
    }
}
