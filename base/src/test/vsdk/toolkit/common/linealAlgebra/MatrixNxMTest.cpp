#include <gtest/gtest.h>
#include "vsdk/toolkit/common/linealAlgebra/MatrixNxM.h"
#include "vsdk/toolkit/common/linealAlgebra/exceptions/MatrixExceptions.h"
TEST(MatrixNxMTest, DeterminantInverse) {
    // 1. Arrange
    MatrixNxM m = MatrixNxM(2,2).withVal(0,0,4).withVal(0,1,7).withVal(1,0,2).withVal(1,1,6);

    // Action
    const double determinant = m.determinant();
    const MatrixNxM product = m.multiply(m.inverse());

    // Assert
    EXPECT_NEAR(determinant, 10.0, 1e-9);
    EXPECT_TRUE(product.epsilonEquals(MatrixNxM(2,2), 1e-8));
}

TEST(MatrixNxMTest, Exceptions) {
    // Action / Assert
    EXPECT_THROW(MatrixNxM(0,2), MatrixDimensionMismatchException);
    EXPECT_THROW(MatrixNxM(2,3).determinant(), MatrixNotSquareException);
    EXPECT_THROW(MatrixNxM(1,1).buildMinor(0,0), MatrixDimensionMismatchException);
}
