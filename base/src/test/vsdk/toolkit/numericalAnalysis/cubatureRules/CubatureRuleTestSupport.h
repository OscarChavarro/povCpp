#ifndef __CUBATURE_RULE_TEST_SUPPORT__
#define __CUBATURE_RULE_TEST_SUPPORT__

#include <cmath>
#include "vsdk/toolkit/numericalAnalysis/cubatureRules/CubatureRule.h"
#include "vsdk/toolkit/numericalAnalysis/CharacterizationHash.h"

/**
Exact mean values of monomials over the domains of the rules, and the
largest relative error of a rule over all monomials of one total degree
*/
class CubatureRuleTestSupport {
  public:
    enum Domain {
        UNIT_SQUARE,
        STANDARD_TRIANGLE,
        UNIT_BOX
    };

    static double factorial(int n) {
        double r = 1.0;
        for ( int i = 2; i <= n; i++ ) {
            r *= i;
        }
        return r;
    }

    /** Mean of u^a v^b t^c over the domain (c = 0 on 2D domains) */
    static double exactMean(Domain domain, int a, int b, int c) {
        switch ( domain ) {
            case STANDARD_TRIANGLE:
                // Integral over the triangle a! b! / (a + b + 2)!, area 1/2
                return 2.0 * factorial(a) * factorial(b) / factorial(a + b + 2);
            case UNIT_BOX:
                return 1.0 / ((a + 1.0) * (b + 1.0) * (c + 1.0));
            default:
                return 1.0 / ((a + 1.0) * (b + 1.0));
        }
    }

    static double ruleMean(const CubatureRule &rule, int a, int b, int c) {
        double sum = 0.0;
        for ( int k = 0; k < rule.getNumberOfNodes(); k++ ) {
            sum += rule.getWeight(k) * std::pow(rule.getU(k), a) * std::pow(rule.getV(k), b) * std::pow(rule.getT(k), c);
        }
        return sum;
    }

    static double worstRelativeError(const CubatureRule &rule, Domain domain, int degree) {
        double worst = 0.0;
        const int maximumC = domain == UNIT_BOX ? degree : 0;
        for ( int c = 0; c <= maximumC; c++ ) {
            for ( int a = 0; a + c <= degree; a++ ) {
                const int b = degree - a - c;
                const double exact = exactMean(domain, a, b, c);
                const double error = std::fabs(ruleMean(rule, a, b, c) - exact) / exact;
                worst = error > worst ? error : worst;
            }
        }
        return worst;
    }

    /** True when both rules have the same degree and bit-identical nodes and weights, in the same order */
    static bool sameNodes(const CubatureRule &a, const CubatureRule &b) {
        if ( a.getNumberOfNodes() != b.getNumberOfNodes() || a.getDegree() != b.getDegree() ) {
            return false;
        }
        for ( int k = 0; k < a.getNumberOfNodes(); k++ ) {
            if ( a.getU(k) != b.getU(k) || a.getV(k) != b.getV(k) || a.getT(k) != b.getT(k) ||
                 a.getWeight(k) != b.getWeight(k) ) {
                return false;
            }
        }
        return true;
    }

    /** True when the rule has a node at (u, v, t) with weight w, up to rounding of the tables */
    static bool hasNode(const CubatureRule &rule, double u, double v, double t, double w) {
        for ( int k = 0; k < rule.getNumberOfNodes(); k++ ) {
            if ( std::fabs(rule.getU(k) - u) < 1.0e-12 && std::fabs(rule.getV(k) - v) < 1.0e-12 &&
                 std::fabs(rule.getT(k) - t) < 1.0e-12 && std::fabs(rule.getWeight(k) - w) < 1.0e-14 ) {
                return true;
            }
        }
        return false;
    }

    /**
    The n-node Gauss-Legendre rule [GAUS1815] mapped to [0, 1], weights
    summing to 1: the nodes are the roots of the Legendre polynomial P_n,
    found by Newton's method on the three-term recurrence
    (k + 1) P_(k+1) = (2k + 1) x P_k - k P_(k-1), and the weights over
    [-1, 1] are 2 / ((1 - x^2) P_n'(x)^2), halved by the mapping
    */
    static void gaussLegendre(int n, double nodes[], double weights[]) {
        const double pi = 3.14159265358979323846;
        for ( int i = 0; i < n; i++ ) {
            double x = std::cos(pi * (i + 0.75) / (n + 0.5));
            double derivative = 1.0;
            for ( int iteration = 0; iteration < 100; iteration++ ) {
                double previous = 1.0;
                double current = x;
                for ( int k = 1; k < n; k++ ) {
                    const double next = ((2.0 * k + 1.0) * x * current - k * previous) / (k + 1.0);
                    previous = current;
                    current = next;
                }
                derivative = n * (x * current - previous) / (x * x - 1.0);
                const double step = current / derivative;
                x -= step;
                if ( std::fabs(step) < 1.0e-17 ) {
                    break;
                }
            }
            nodes[i] = (x + 1.0) / 2.0;
            weights[i] = 1.0 / ((1.0 - x * x) * derivative * derivative);
        }
    }

    static unsigned long long hashOf(const CubatureRule &rule) {
        CharacterizationHash hash;
        hash.addUnsigned(static_cast<unsigned>(rule.getNumberOfNodes()));
        for ( int k = 0; k < rule.getNumberOfNodes(); k++ ) {
            hash.addDouble(rule.getU(k));
            hash.addDouble(rule.getV(k));
            hash.addDouble(rule.getT(k));
            hash.addDouble(rule.getWeight(k));
        }
        return hash.getHash();
    }
};

#endif
