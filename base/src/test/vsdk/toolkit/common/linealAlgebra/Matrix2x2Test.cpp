#include <gtest/gtest.h>
#include "vsdk/toolkit/common/linealAlgebra/Matrix2x2.h"

TEST(Matrix2x2Test, IdentityAndAccessors) {
    // 1. Arrange
    const Matrix2x2 identity;
    const Matrix2x2 m(0.5, 0.25, -1.0, 2.0, 3.0, -4.0);

    // Action
    const double value1 = identity.get(0, 0);
    const double value2 = identity.get(0, 1);
    const double value3 = identity.get(1, 0);
    const double value4 = identity.get(1, 1);
    const double translation1 = identity.getTranslation(0);
    const double value5 = m.get(1, 0);
    const double translation2 = m.getTranslation(1);

    // Assert
    EXPECT_EQ(value1, 1.0);
    EXPECT_EQ(value2, 0.0);
    EXPECT_EQ(value3, 0.0);
    EXPECT_EQ(value4, 1.0);
    EXPECT_EQ(translation1, 0.0);
    EXPECT_EQ(value5, -1.0);
    EXPECT_EQ(translation2, -4.0);
}

TEST(Matrix2x2Test, TransformPoint) {
    // 1. Arrange
    const Matrix2x2 m(0.5, 0.0, 0.0, 0.5, 0.5, 0.0);
    const Matrix2x2 g(0.3, 0.7, 1.1, 1.3, 0.2, 0.9);

    // Action
    const Vector2Dd p = m.transformPoint(Vector2Dd(1.0, 1.0));
    const Vector2Dd q = g.transformPoint(Vector2Dd(0.6, 0.1));

    // Assert
    EXPECT_EQ(p.x, 1.0);
    EXPECT_EQ(p.y, 0.5);
    EXPECT_EQ(q.x, 0.3 * 0.6 + 0.7 * 0.1 + 0.2);
    EXPECT_EQ(q.y, 1.1 * 0.6 + 1.3 * 0.1 + 0.9);
}

TEST(Matrix2x2Test, MultiplyComposes) {
    // 1. Arrange
    const Matrix2x2 a(0.5, 0.0, 0.0, 0.5, 0.5, 0.0);
    const Matrix2x2 b(0.5, 0.0, 0.0, 0.5, 0.0, 0.5);
    const Vector2Dd p(0.3, 0.6);

    // Action
    const Vector2Dd composed = a.multiply(b).transformPoint(p);
    const Vector2Dd stepwise = a.transformPoint(b.transformPoint(p));
    const Matrix2x2 product = Matrix2x2().multiply(a);

    // Assert
    EXPECT_EQ(composed.x, stepwise.x);
    EXPECT_EQ(composed.y, stepwise.y);
    EXPECT_TRUE(product == a);
}
