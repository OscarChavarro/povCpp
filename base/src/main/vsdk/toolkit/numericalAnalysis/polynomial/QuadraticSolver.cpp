#include "java/lang/Math.h"
#include "vsdk/toolkit/numericalAnalysis/polynomial/QuadraticSolver.h"
int
QuadraticSolver::solve(const double *coefficients, double *roots)
{
    double quadraticCoefficient = coefficients[0];
    double linearCoefficient = -coefficients[1];
    double constantCoefficient = coefficients[2];
    if (quadraticCoefficient == 0.0) {
        if (linearCoefficient == 0.0) {
            return 0;
        }
        roots[0] = constantCoefficient / linearCoefficient;
        return 1;
    }
    double discriminant = linearCoefficient * linearCoefficient -
        4.0 * quadraticCoefficient * constantCoefficient;
    if (discriminant < 0.0) {
        return 0;
    }
    if (discriminant == 0.0) {
        roots[0] = 0.5 * linearCoefficient / quadraticCoefficient;
        return 1;
    }
    discriminant = java::Math::sqrt(discriminant);
    // The root whose numerator would subtract similar numbers is obtained
    // from the product of the roots
    if (linearCoefficient >= 0.0) {
        double numerator = linearCoefficient + discriminant;
        roots[0] = numerator / (2.0 * quadraticCoefficient);
        roots[1] = 2.0 * constantCoefficient / numerator;
    } else {
        double numerator = linearCoefficient - discriminant;
        roots[0] = 2.0 * constantCoefficient / numerator;
        roots[1] = numerator / (2.0 * quadraticCoefficient);
    }
    return 2;
}
