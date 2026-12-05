#include <gtest/gtest.h>
#include "vsdk/toolkit/common/linealAlgebra/Vector2Dd.h"

TEST(Vector2DdTest, AddAndScale) {
    // Action
    const Vector2Dd add = Vector2Dd(1.5, -2.0).add(Vector2Dd(-0.5, 3.0));
    const Vector2Dd product = Vector2Dd(2.0, -3.0).multiply(2.5);

    // Assert
    EXPECT_TRUE(add.epsilonEquals(Vector2Dd(1.0, 1.0), 1e-9));
    EXPECT_TRUE(product.epsilonEquals(Vector2Dd(5.0, -7.5), 1e-12));
}

TEST(Vector2DdTest, SubtractAndLengthSquared) {
    // Action
    const Vector2Dd d = Vector2Dd(4.0, -1.0).subtract(Vector2Dd(1.0, 3.0));
    const double lengthSquared = d.lengthSquared();

    // Assert
    EXPECT_EQ(d.x, 3.0);
    EXPECT_EQ(d.y, -4.0);
    EXPECT_EQ(lengthSquared, 25.0);
}
