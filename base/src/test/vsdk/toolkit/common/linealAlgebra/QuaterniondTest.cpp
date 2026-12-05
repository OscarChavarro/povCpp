#include <cmath>
#include <gtest/gtest.h>
#include "vsdk/toolkit/common/linealAlgebra/Quaterniond.h"

TEST(QuaterniondTest, RotationAndConjugate) {
    // 1. Arrange
    double half90 = M_PI / 4.0;
    Quaterniond q(Vector3Dd(0.0, 0.0, std::sin(half90)), std::cos(half90));

    // Action
    const Vector3Dd rotate = q.rotate(Vector3Dd(1,0,0));
    const Vector3Dd direction = q.conjugated().direction();
    const Vector3Dd product = q.direction().multiply(-1.0);

    // Assert
    EXPECT_TRUE(rotate.epsilonEquals(Vector3Dd(0,1,0), 1e-8));
    EXPECT_TRUE(direction.epsilonEquals(product, 1e-9));
}
