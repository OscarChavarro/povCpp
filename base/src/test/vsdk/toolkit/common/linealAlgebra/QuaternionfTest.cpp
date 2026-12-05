#include <cmath>
#include <gtest/gtest.h>
#include "vsdk/toolkit/common/linealAlgebra/Quaternionf.h"

TEST(QuaternionfTest, RotationAndConjugate) {
    // 1. Arrange
    float half90 = (float)M_PI / 4.0f;
    Quaternionf q(Vector3Df(0.0f, 0.0f, std::sin(half90)), std::cos(half90));

    // Action
    const Vector3Df rotate = q.rotate(Vector3Df(1,0,0));
    const Vector3Df direction = q.conjugated().direction();
    const Vector3Df product = q.direction().multiply(-1.0f);

    // Assert
    EXPECT_TRUE(rotate.epsilonEquals(Vector3Df(0,1,0), 1e-4f));
    EXPECT_TRUE(direction.epsilonEquals(product, 1e-5f));
}
