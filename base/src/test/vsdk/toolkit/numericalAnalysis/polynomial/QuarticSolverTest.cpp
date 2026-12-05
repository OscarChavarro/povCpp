#include <cmath>
#include <gtest/gtest.h>
#include "vsdk/toolkit/numericalAnalysis/polynomial/QuarticSolver.h"

static int solveQuartic(const double *coefficients, double *roots) {
    return QuarticSolver::solve(coefficients, roots, 0.0, 1.0e-10);
}

static bool containsRoot(const double *roots, int count, double expected, double tolerance) {
    int i;

    for ( i = 0; i < count; i++ ) {
        if ( fabs(roots[i] - expected) <= tolerance ) {
            return true;
        }
    }
    return false;
}

// x (x - 1)(x - 2)(x - 3)
TEST(QuarticSolverTest, ZeroIsARootWithoutConstantTerm) {
    // 1. Arrange
    const double coefficients[] = {1, -6, 11, -6, 0};
    double roots[4];
    int i;

    // Action
    const int count = solveQuartic(coefficients, roots);

    // Assert
    ASSERT_EQ(count, 4);
    for ( i = 0; i < 4; i++ ) {
        EXPECT_TRUE(containsRoot(roots, count, i, 1.0e-7));
    }
}

// A large coefficient is as difficult with a sign as with the other
TEST(QuarticSolverTest, SmallRootIsPositiveWithHugeNegativeCoefficient) {
    // 1. Arrange
    const double coefficients[] = {1, 0, 0, -1.0e12, 1};
    double roots[4];

    // Action
    const int count = solveQuartic(coefficients, roots);

    // Assert
    ASSERT_EQ(count, 2);
    const int smaller = roots[0] < roots[1] ? 0 : 1;
    EXPECT_GE(roots[smaller], 0.0);
    EXPECT_NEAR(roots[smaller], 0.0, 1.0e-9);
    EXPECT_NEAR(roots[1 - smaller], 1.0e4, 1.0e-4);
}

TEST(QuarticSolverTest, RepeatedRootsAreFound) {
    // 1. Arrange
    // (x - 1)^2 (x - 2)^2, (x - 1)^3 (x - 2) and (x + 3)^2 (x - 5)^2
    const double coefficients[][5] = {
        {1, -6, 13, -12, 4}, {1, -5, 9, -7, 2}, {1, -4, -26, 60, 225}};
    const double expected[][2] = {{1, 2}, {1, 2}, {-3, 5}};
    int k;

    for ( k = 0; k < 3; k++ ) {
        double roots[4];

        // Action
        const int count = solveQuartic(coefficients[k], roots);

        // Assert
        EXPECT_TRUE(containsRoot(roots, count, expected[k][0], 1.0e-4));
        EXPECT_TRUE(containsRoot(roots, count, expected[k][1], 1.0e-4));
    }
}
