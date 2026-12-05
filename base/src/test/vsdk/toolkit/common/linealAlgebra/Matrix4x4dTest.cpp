#include <cmath>
#include <gtest/gtest.h>
#include "vsdk/toolkit/common/VSDKFatalException.h"
#include "vsdk/toolkit/common/linealAlgebra/Matrix4x4d.h"

TEST(Matrix4x4dTest, TranslationRotationInverse) {
    // 1. Arrange
    Matrix4x4d t = Matrix4x4d().translation(5, -2, 1.5);
    Matrix4x4d r = Matrix4x4d().axisRotation(M_PI/2.0, 0,0,1);
    Matrix4x4d m = Matrix4x4d().scale(2,3,4).multiply(Matrix4x4d().translation(5,-1,2));

    // Action
    const Vector3Dd product1 = t.multiply(Vector3Dd(1,2,3));
    const Vector3Dd product2 = r.multiply(Vector3Dd(1,0,0));
    const Matrix4x4d product3 = m.multiply(m.invert());

    // Assert
    EXPECT_TRUE(product1.epsilonEquals(Vector3Dd(6,0,4.5), 1e-9));
    EXPECT_TRUE(product2.epsilonEquals(Vector3Dd(0,1,0), 1e-8));
    EXPECT_TRUE(product3.epsilonEquals(Matrix4x4d(), 1e-6));
}

TEST(Matrix4x4dTest, ScaleOfAnySizeIsInvertible) {
    // 1. Arrange
    const double factors[] = {0.005, 0.001, 10000.0};
    int k;
    int i;

    for ( k = 0; k < 3; k++ ) {
        // Action
        const Matrix4x4d inverse =
            Matrix4x4d().scale(factors[k], factors[k], factors[k]).invert();

        // Assert
        for ( i = 0; i < 3; i++ ) {
            EXPECT_NEAR(inverse.get(i, i) * factors[k], 1.0, 1.0e-9);
        }
        EXPECT_NEAR(inverse.get(3, 3), 1.0, 1.0e-9);
    }
}

TEST(Matrix4x4dTest, SingularMatrixIsNotInvertible) {
    // 1. Arrange
    const Matrix4x4d flat = Matrix4x4d().scale(1.0, 1.0, 0.0);

    // Action / Assert
    EXPECT_THROW(flat.invert(), VSDKFatalException);
}
