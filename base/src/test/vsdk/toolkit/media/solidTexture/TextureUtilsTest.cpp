#include <cmath>
#include <gtest/gtest.h>
#include "vsdk/toolkit/media/solidTexture/TextureUtils.h"

TEST(TextureUtilsTest, FloorOfAnyNumberIsTheOneOfTheStandardLibrary) {
    // 1. Arrange
    const double values[] = {0.0, 0.25, 3.0, 3.75, -0.25, -7.5, -1.0, -2.0, 1.0e9};
    int i;

    for ( i = 0; i < 9; i++ ) {
        // Action
        const double result = TextureUtils::floorInline(values[i]);

        // Assert
        EXPECT_EQ(result, floor(values[i]));
    }
}
