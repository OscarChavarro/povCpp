#include <cmath>
#include <gtest/gtest.h>
#include "vsdk/toolkit/numericalAnalysis/polynomial/CubicSolver.h"

static bool containsRoot(const double *roots, int count, double expected, double tolerance) {
    int i;

    for ( i = 0; i < count; i++ ) {
        if ( fabs(roots[i] - expected) <= tolerance ) {
            return true;
        }
    }
    return false;
}

TEST(CubicSolverTest, EverySolutionOfATripleRootIsTheRoot) {
    // 1. Arrange
    const double values[] = {0.0, 1.0, -2.5, 0.1};
    int k;
    int i;

    for ( k = 0; k < 4; k++ ) {
        // The coefficients of (x - root)^3
        const double root = values[k];
        double coefficients[4];
        coefficients[0] = 1;
        coefficients[1] = -3 * root;
        coefficients[2] = 3 * root * root;
        coefficients[3] = -root * root * root;
        double roots[3];

        // Action
        const int count = CubicSolver::solve(coefficients, roots);

        // Assert
        // A perturbation e of the coefficients moves a triple root by the cube root of e
        EXPECT_GT(count, 0);
        for ( i = 0; i < count; i++ ) {
            EXPECT_NEAR(roots[i], root, 1.0e-4);
        }
    }
}

TEST(CubicSolverTest, DoubleRootsAreNotLost) {
    // 1. Arrange
    const double values[][2] = {{-2, 3}, {3, -2}, {0, 1}, {0.1, 0.7}, {-7, 0.3}};
    int k;

    for ( k = 0; k < 5; k++ ) {
        // The coefficients of (x - single) (x - twice)^2
        const double single = values[k][0];
        const double twice = values[k][1];
        double coefficients[4];
        coefficients[0] = 1;
        coefficients[1] = -(single + 2 * twice);
        coefficients[2] = twice * twice + 2 * single * twice;
        coefficients[3] = -single * twice * twice;
        double roots[3];

        // Action
        const int count = CubicSolver::solve(coefficients, roots);

        // Assert
        EXPECT_TRUE(containsRoot(roots, count, single, 1.0e-6));
        EXPECT_TRUE(containsRoot(roots, count, twice, 1.0e-6));
    }
}

// With an almost null leading coefficient there is a huge root, and the other
// two are near the ones of the quadratic equation x^2 - 4 = 0
TEST(CubicSolverTest, SmallRootsAreKeptWithAlmostNullLeadingCoefficient) {
    // 1. Arrange
    const double values[] = {1.0e-7, 1.0e-10, -1.0e-10, 1.0e-13, -1.0e-30, 1.0e-51, -1.0e-60};
    int k;

    for ( k = 0; k < 7; k++ ) {
        const double coefficients[] = {values[k], 1, 0, -4};
        double roots[3];

        // Action
        const int count = CubicSolver::solve(coefficients, roots);

        // Assert
        ASSERT_EQ(count, 3);
        EXPECT_TRUE(containsRoot(roots, count, 2, 1.0e-6));
        EXPECT_TRUE(containsRoot(roots, count, -2, 1.0e-6));
    }
}

// Like the previous one with x^2 + 4 = 0, which does not have real roots
TEST(CubicSolverTest, NoRootsAreInventedWithAlmostNullLeadingCoefficient) {
    // 1. Arrange
    const double values[] = {1.0e-7, 1.0e-10, -1.0e-10, 1.0e-13, -1.0e-30, 1.0e-51, -1.0e-60};
    int k;

    for ( k = 0; k < 7; k++ ) {
        const double coefficients[] = {values[k], 1, 0, 4};
        double roots[3];

        // Action
        const int count = CubicSolver::solve(coefficients, roots);

        // Assert
        ASSERT_EQ(count, 1);
        EXPECT_NEAR(roots[0] * values[k], -1, 1.0e-6);
    }
}
