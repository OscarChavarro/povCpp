#include <cmath>
#include <gtest/gtest.h>
#include "vsdk/toolkit/numericalAnalysis/polynomial/PolynomialSolver.h"

static const double SOLVER_EPSILON = 1.0e-10;

static int solvePolynomial(int order, const double *coefficients, double *roots) {
    const PolynomialSolver solver(order, coefficients);
    return solver.solve(roots, 0.0, SOLVER_EPSILON);
}

// The only visible root used to be reported as the middle of the search interval
TEST(PolynomialSolverTest, SingleVisibleRootIsNotTheMiddleOfTheInterval) {
    // 1. Arrange
    const double coefficients[] = {1, -9, -9, -9};
    double roots[PolynomialSolver::MAX_ORDER];

    // Action
    const int count = solvePolynomial(3, coefficients, roots);

    // Assert
    ASSERT_EQ(count, 1);
    const double x = roots[0];
    EXPECT_GT(x, 9.0);
    EXPECT_LT(x, 11.0);
    EXPECT_NEAR(((x - 9) * x - 9) * x - 9, 0.0, 1.0e-6);
}

// A cubic polynomial of negative constant term and positive leading one has
// an odd number of positive roots, all of them under the bound of Cauchy
TEST(PolynomialSolverTest, RootsOfSmallIntegerCubicsAnnulThem) {
    int a;
    int b;
    int c;
    int i;

    for ( a = -5; a <= 5; a++ ) {
        for ( b = -5; b <= 5; b++ ) {
            for ( c = 1; c <= 5; c++ ) {
                // 1. Arrange
                double coefficients[4];
                coefficients[0] = 1;
                coefficients[1] = a;
                coefficients[2] = b;
                coefficients[3] = -c;
                double roots[PolynomialSolver::MAX_ORDER];

                // Action
                const int count = solvePolynomial(3, coefficients, roots);

                // Assert
                EXPECT_GT(count, 0);
                for ( i = 0; i < count; i++ ) {
                    const double x = roots[i];
                    EXPECT_GE(x, 0.0);
                    EXPECT_LE(x, 6.0);
                    EXPECT_NEAR(((x + a) * x + b) * x - c, 0.0, 1.0e-5);
                }
            }
        }
    }
}

// When the degree falls two or more steps between two terms of the Sturm
// sequence, the sign of the remainder has to be kept
TEST(PolynomialSolverTest, QuarticsWithoutInnerTermsHaveOnePositiveRoot) {
    // 1. Arrange
    const double huge[] = {1, 0, 0, 1.0e12, -1.0e12};
    const double large[] = {1, 0, 0, 1.0e3, -1.0e3};
    const double small[] = {1, 0, 0, -1, -1};
    double hugeRoots[PolynomialSolver::MAX_ORDER];
    double largeRoots[PolynomialSolver::MAX_ORDER];
    double smallRoots[PolynomialSolver::MAX_ORDER];

    // Action
    const int hugeCount = solvePolynomial(4, huge, hugeRoots);
    const int largeCount = solvePolynomial(4, large, largeRoots);
    const int smallCount = solvePolynomial(4, small, smallRoots);

    // Assert
    ASSERT_EQ(hugeCount, 1);
    ASSERT_EQ(largeCount, 1);
    ASSERT_EQ(smallCount, 1);
    EXPECT_NEAR(hugeRoots[0], 1.0, 1.0e-7);
    EXPECT_NEAR(largeRoots[0], 0.9990039781390381, 1.0e-7);
    EXPECT_NEAR(smallRoots[0], 1.2207440846057596, 1.0e-7);
}
