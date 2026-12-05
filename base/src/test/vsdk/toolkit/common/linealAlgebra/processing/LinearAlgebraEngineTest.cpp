#include <gtest/gtest.h>
#include "vsdk/toolkit/common/linealAlgebra/MatrixNxM.h"
#include "vsdk/toolkit/common/linealAlgebra/exceptions/MatrixExceptions.h"
#include "vsdk/toolkit/common/linealAlgebra/processing/LinearAlgebraEngine.h"

static const ComputeStrategy STRATEGIES[] = {NAIVE_COFACTOR_CPU, LU_CPU, GAUSS_CPU};

static MatrixNxM matrix2x2(double a, double b, double c, double d) {
    return MatrixNxM(2, 2).withVal(0, 0, a).withVal(0, 1, b).withVal(1, 0, c).withVal(1, 1, d);
}

TEST(LinearAlgebraEngineTest, InverseOfOneElementIsItsReciprocal) {
    // 1. Arrange
    const MatrixNxM four = MatrixNxM(1, 1).withVal(0, 0, 4);
    int k;

    for ( k = 0; k < 3; k++ ) {
        // Action
        const MatrixNxM inverse = LinearAlgebraEngine::fromStrategy(STRATEGIES[k]).inverse(four);

        // Assert
        EXPECT_EQ(inverse.getVal(0, 0), 0.25);
    }
}

TEST(LinearAlgebraEngineTest, SingularMatrixHasNullDeterminantAndNoInverse) {
    // 1. Arrange
    const MatrixNxM singular = matrix2x2(1, 2, 2, 4);
    int k;

    for ( k = 0; k < 3; k++ ) {
        const LinearAlgebraEngine engine = LinearAlgebraEngine::fromStrategy(STRATEGIES[k]);

        // Action
        const double determinant = engine.determinant(singular);

        // Assert
        EXPECT_EQ(determinant, 0.0);
        EXPECT_THROW(engine.inverse(singular), MatrixSingularException);
    }
}

// A small determinant or pivot does not make a matrix singular
TEST(LinearAlgebraEngineTest, DiagonalsOfAnyScaleAreNotSingular) {
    // 1. Arrange
    const MatrixNxM small = matrix2x2(1.0e-7, 0, 0, 1.0e-7);
    const MatrixNxM mixed = matrix2x2(1.0e-7, 0, 0, 1.0e7);
    int k;

    for ( k = 0; k < 3; k++ ) {
        const LinearAlgebraEngine engine = LinearAlgebraEngine::fromStrategy(STRATEGIES[k]);

        // Action
        const double determinant = engine.determinant(mixed);
        const MatrixNxM smallInverse = engine.inverse(small);
        const MatrixNxM mixedInverse = engine.inverse(mixed);

        // Assert
        EXPECT_NEAR(determinant, 1.0, 1.0e-12);
        EXPECT_NEAR(smallInverse.getVal(0, 0), 1.0e7, 1.0e-6);
        EXPECT_NEAR(smallInverse.getVal(1, 1), 1.0e7, 1.0e-6);
        EXPECT_NEAR(mixedInverse.getVal(0, 0), 1.0e7, 1.0e-6);
        EXPECT_NEAR(mixedInverse.getVal(1, 1), 1.0e-7, 1.0e-18);
    }
}

// The cofactors of a singular matrix need the determinants of singular minors
TEST(LinearAlgebraEngineTest, CofactorsOfASingularMatrixExist) {
    // 1. Arrange
    const MatrixNxM diagonal = MatrixNxM(3, 3).withVal(2, 2, 0.0);

    // Action
    const MatrixNxM cofactors = diagonal.cofactors();

    // Assert
    EXPECT_EQ(cofactors.getVal(0, 0), 0.0);
    EXPECT_EQ(cofactors.getVal(2, 2), 1.0);
}
