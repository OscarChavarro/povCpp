#include "java/lang/Math.h"
#include "vsdk/toolkit/numericalAnalysis/polynomial/CubicSolver.h"
#include "vsdk/toolkit/numericalAnalysis/polynomial/QuadraticSolver.h"
double
CubicSolver::absoluteValue(double x)
{
    return (x < 0.0) ? (0.0 - x) : x;
}

/**
Solves x^3 + a x^2 + b x + c = 0 when one root, near -a, is much larger than
the other two. It is the case of an original equation whose leading coefficient
is almost zero. The reduced equation would lose the small roots by rounding, so
they are obtained from the quadratic equation which remains after dividing by
the large one. The lowest root goes first, as in the general case.
*/
int
CubicSolver::solveWithDominantRoot(double a, double b, double c, double *roots)
{
    // The large root is a * u, so there are no powers of a which can overflow
    double linear = b / a / a;
    double constant = c / a / a / a;
    double u = -1.0;
    for (int i = 0; i < DOMINANT_ROOT_ITERATIONS; i++) {
        u -= (((u + 1.0) * u + linear) * u + constant) / ((3.0 * u + 2.0) * u + linear);
    }
    double dominantRoot = a * u;
    double quadratic[3];
    double smallRoots[2];
    quadratic[0] = 1.0;
    quadratic[2] = -c / dominantRoot;
    quadratic[1] = (quadratic[2] - b) / dominantRoot;
    int smallRootCount = QuadraticSolver::solve(quadratic, smallRoots);
    int rootCount = 0;
    if (dominantRoot < 0.0) {
        roots[rootCount++] = dominantRoot;
    }
    for (int i = smallRootCount - 1; i >= 0; i--) {
        roots[rootCount++] = smallRoots[i];
    }
    if (dominantRoot >= 0.0) {
        roots[rootCount++] = dominantRoot;
    }
    return rootCount;
}

int
CubicSolver::solve(const double *coefficients, double *roots)
{
    double scaleFactor;
    double angle;
    double firstNormalizedCoefficient;
    double secondNormalizedCoefficient;
    double thirdNormalizedCoefficient;
    double leadingCoefficient = coefficients[0];
    if (leadingCoefficient == 0.0) {
        return QuadraticSolver::solve(&coefficients[1], roots);
    }
    if (leadingCoefficient != 1.0) {
        firstNormalizedCoefficient = coefficients[1] / leadingCoefficient;
        secondNormalizedCoefficient = coefficients[2] / leadingCoefficient;
        thirdNormalizedCoefficient = coefficients[3] / leadingCoefficient;
    } else {
        firstNormalizedCoefficient = coefficients[1];
        secondNormalizedCoefficient = coefficients[2];
        thirdNormalizedCoefficient = coefficients[3];
    }
    double magnitude = CubicSolver::absoluteValue(firstNormalizedCoefficient);
    if (CubicSolver::absoluteValue(secondNormalizedCoefficient) / magnitude <
            DOMINANT_ROOT_LINEAR_LIMIT * magnitude &&
        CubicSolver::absoluteValue(thirdNormalizedCoefficient) / magnitude / magnitude <
            DOMINANT_ROOT_CONSTANT_LIMIT * magnitude) {
        return CubicSolver::solveWithDominantRoot(firstNormalizedCoefficient,
            secondNormalizedCoefficient, thirdNormalizedCoefficient, roots);
    }
    double firstCoefficientSquared = firstNormalizedCoefficient * firstNormalizedCoefficient;
    double quadraticTerm = (firstCoefficientSquared - 3.0 * secondNormalizedCoefficient) / 9.0;
    double cubicTerm = (2.0 * firstCoefficientSquared * firstNormalizedCoefficient -
        9.0 * firstNormalizedCoefficient * secondNormalizedCoefficient +
        27.0 * thirdNormalizedCoefficient) /
        54.0;
    double quadraticTermCubed = quadraticTerm * quadraticTerm * quadraticTerm;
    double cubicTermSquared = cubicTerm * cubicTerm;
    double discriminant = quadraticTermCubed - cubicTermSquared;
    double offset = firstNormalizedCoefficient / 3.0;
    if (discriminant >= 0.0) {
        if (quadraticTermCubed == 0.0) {
            // Triple root
            roots[0] = -offset;
            roots[1] = -offset;
            roots[2] = -offset;
            return 3;
        }
        discriminant = java::Math::max(-1.0, java::Math::min(1.0, cubicTerm / java::Math::sqrt(quadraticTermCubed)));
        angle = java::Math::acos(discriminant) / 3.0;
        scaleFactor = -2.0 * java::Math::sqrt(quadraticTerm);
        roots[0] = scaleFactor * java::Math::cos(angle) - offset;
        roots[1] = scaleFactor * java::Math::cos(angle + TWO_PI_3) - offset;
        roots[2] = scaleFactor * java::Math::cos(angle + TWO_PI_43) - offset;
        return 3;
    }
    scaleFactor = java::Math::pow(
        java::Math::sqrt(cubicTermSquared - quadraticTermCubed) +
            CubicSolver::absoluteValue(cubicTerm),
        1.0 / 3.0);
    if (cubicTerm < 0) {
        roots[0] = (scaleFactor + quadraticTerm / scaleFactor) - offset;
    } else {
        roots[0] = -(scaleFactor + quadraticTerm / scaleFactor) - offset;
    }
    if (-discriminant <= DOUBLE_ROOT_TOLERANCE * cubicTermSquared) {
        // Double root, whose discriminant is negative only by rounding
        roots[1] = -0.5 * (roots[0] + offset) - offset;
        roots[2] = roots[1];
        return 3;
    }
    return 1;
}
