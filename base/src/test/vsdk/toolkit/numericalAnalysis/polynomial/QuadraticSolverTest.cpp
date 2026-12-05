#include <gtest/gtest.h>
#include "vsdk/toolkit/numericalAnalysis/polynomial/QuadraticSolver.h"

// The discriminant is tiny, or the two terms of the numerator almost cancel
TEST(QuadraticSolverTest, RootsArePreciseForCoefficientsOfAnyScale) {
    // 1. Arrange
    // a, b, c, smaller root, larger root
    const double cases[][5] = {
        {1.0e-11, 0, -1.0e-11, -1, 1},
        {-1.0e-11, 0, 4.0e-11, -2, 2},
        {1.0e-12, 1, -2, -1.000000000002e12, 2},
        {1, -1.0e9, 1, 1.0e-9, 1.0e9}};
    int k;

    for ( k = 0; k < 4; k++ ) {
        double roots[2];

        // Action
        const int count = QuadraticSolver::solve(cases[k], roots);

        // Assert
        ASSERT_EQ(count, 2);
        const int smaller = roots[0] < roots[1] ? 0 : 1;
        EXPECT_NEAR(roots[smaller] / cases[k][3], 1.0, 1.0e-9);
        EXPECT_NEAR(roots[1 - smaller] / cases[k][4], 1.0, 1.0e-9);
    }
}
