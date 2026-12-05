#include <gtest/gtest.h>
#include "vsdk/toolkit/common/linealAlgebra/Vector2Df.h"

TEST(Vector2DfTest, AddAndScale) {
    // Action
    const Vector2Df add = Vector2Df(1.5f, -2.0f).add(Vector2Df(-0.5f, 3.0f));
    const Vector2Df product = Vector2Df(2.0f, -3.0f).multiply(2.5f);

    // Assert
    EXPECT_TRUE(add.epsilonEquals(Vector2Df(1.0f, 1.0f), 1e-6f));
    EXPECT_TRUE(product.epsilonEquals(Vector2Df(5.0f, -7.5f), 1e-5f));
}

TEST(Vector2DfTest, SubtractAndLengthSquared) {
    // Action
    const Vector2Df d = Vector2Df(4.0f, -1.0f).subtract(Vector2Df(1.0f, 3.0f));
    const float lengthSquared = d.lengthSquared();

    // Assert
    EXPECT_EQ(d.x(), 3.0f);
    EXPECT_EQ(d.y(), -4.0f);
    EXPECT_EQ(lengthSquared, 25.0f);
}
