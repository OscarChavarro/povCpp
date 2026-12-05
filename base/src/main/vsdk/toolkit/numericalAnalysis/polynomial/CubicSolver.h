#ifndef __CUBIC_SOLVER__
#define __CUBIC_SOLVER__

class CubicSolver {
  private:
    static constexpr double TWO_PI_3 = 2.0943951023931954923084;
    static constexpr double TWO_PI_43 = 4.1887902047863909846168;
    /** Relative to the square of the cubic term of the reduced equation. */
    static constexpr double DOUBLE_ROOT_TOLERANCE = 1.0e-14;
    /**
    Relative to the square and the cube of the second normalized coefficient.
    Below them one root is thousands of times larger than the other two.
    */
    static constexpr double DOMINANT_ROOT_LINEAR_LIMIT = 1.0e-4;
    static constexpr double DOMINANT_ROOT_CONSTANT_LIMIT = 1.0e-8;
    static constexpr int DOMINANT_ROOT_ITERATIONS = 3;
    static double absoluteValue(double x);
    static int solveWithDominantRoot(double a, double b, double c, double *roots);

  public:
    static int solve(const double *coefficients, double *roots);
};

#endif
