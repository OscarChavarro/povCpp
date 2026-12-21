#include <gtest/gtest.h>
#include <cmath>
#include <vector>
#include "vsdk/toolkit/common/VSDKFatalException.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/numericalAnalysis/CharacterizationHash.h"
#include "vsdk/toolkit/numericalAnalysis/lowDiscrepancySequences/Halton.h"

namespace {

// Documented limit: dimensions 1 to 10, one prime base each
const int MAXIMUM_DIMENSION = 10;

const unsigned FIRST_PRIMES[MAXIMUM_DIMENSION] = {2, 3, 5, 7, 11, 13, 17, 19, 23, 29};

/**
Radical inverse from its definition [CORP1935a], [HALT1960]: the base-b digits
a_0 a_1 ... a_{K-1} of n (least significant first) mirrored about the point,
sum of a_k b^-(k + 1), as the exact fraction (sum of a_k b^(K-1-k)) / b^K
*/
double
radicalInverseOracle(unsigned long long n, unsigned long long b) {
    std::vector<unsigned long long> digits;
    for ( ; n > 0; n /= b ) {
        digits.push_back(n % b);
    }
    unsigned long long numerator = 0;
    unsigned long long denominator = 1;
    for ( unsigned long long digit : digits ) {
        numerator = numerator * b + digit;
        denominator *= b;
    }
    return static_cast<double>(numerator) / static_cast<double>(denominator);
}

}

TEST(HaltonTest, given_everyDimension_when_constructed_then_basesAreTheFirstPrimes) {
    for ( int dimension = 1; dimension <= MAXIMUM_DIMENSION; dimension++ ) {
        // 1. Arrange and 2. Action
        const Halton halton(dimension);

        // 3. Assert
        EXPECT_EQ(halton.getDimension(), dimension);
        for ( int i = 0; i < dimension; i++ ) {
            EXPECT_EQ(halton.getBase(i), FIRST_PRIMES[i]);
        }
    }
}

TEST(HaltonTest, given_maximumDimension_when_coordinatesRequested_then_matchRadicalInverseDefinition) {
    // 1. Arrange
    const Halton halton(MAXIMUM_DIMENSION);
    int wrong = 0;

    // 2. Action
    for ( unsigned index = 0; index < 100000; index++ ) {
        for ( int i = 0; i < MAXIMUM_DIMENSION; i++ ) {
            if ( halton.getCoordinate(index, i) != radicalInverseOracle(index, FIRST_PRIMES[i]) ) {
                wrong++;
            }
        }
    }
    for ( unsigned index = 4294967295u - 1000u; index != 0; index++ ) {
        for ( int i = 0; i < MAXIMUM_DIMENSION; i++ ) {
            if ( halton.getCoordinate(index, i) != radicalInverseOracle(index, FIRST_PRIMES[i]) ) {
                wrong++;
            }
        }
    }

    // 3. Assert
    EXPECT_EQ(wrong, 0);
}

TEST(HaltonTest, given_anyIndex_when_pointRequested_then_equalsItsCoordinates) {
    // 1. Arrange
    const Halton halton(MAXIMUM_DIMENSION);
    double x[MAXIMUM_DIMENSION];

    for ( unsigned index = 0; index < 5000; index += 7 ) {
        // 2. Action
        halton.getPoint(index, x);

        // 3. Assert
        for ( int i = 0; i < MAXIMUM_DIMENSION; i++ ) {
            ASSERT_EQ(x[i], halton.getCoordinate(index, i)) << "index " << index << " coordinate " << i;
        }
    }
}

// Van der Corput property: the first b^k points are the b^k multiples of
// b^-k in [0, 1), one each (rounded to the nearest multiple: the doubles are
// those fractions up to rounding)
TEST(HaltonTest, given_everyBase_when_firstPowerOfBasePoints_then_oneInEachCell) {
    // 1. Arrange
    const Halton halton(MAXIMUM_DIMENSION);

    for ( int i = 0; i < MAXIMUM_DIMENSION; i++ ) {
        const unsigned b = halton.getBase(i);
        unsigned cells = 1;
        while ( cells * b <= 4096 ) {
            cells *= b;
        }
        std::vector<int> hits(cells, 0);

        // 2. Action
        for ( unsigned index = 0; index < cells; index++ ) {
            hits[static_cast<unsigned>(std::floor(halton.getCoordinate(index, i) * cells + 0.5))]++;
        }

        // 3. Assert
        for ( unsigned c = 0; c < cells; c++ ) {
            ASSERT_EQ(hits[c], 1) << "base " << b << " cell " << c;
        }
    }
}

/**
Hash of the 4D points for the indices below 2^20 and the last ones below
2^31 - 1, from the static implementation before the immutable redesign
*/
TEST(HaltonTest, given_dimension4_when_pointsHashed_then_matchPreRedesignOutput) {
    // 1. Arrange
    const Halton halton(4);
    CharacterizationHash hash;
    double x[4];

    // 2. Action
    for ( unsigned index = 0; index < (1u << 20); index++ ) {
        halton.getPoint(index, x);
        for ( int i = 0; i < 4; i++ ) {
            hash.addDouble(x[i]);
        }
    }
    for ( unsigned index = 2147483647u - 1000u; index <= 2147483646u; index++ ) {
        halton.getPoint(index, x);
        for ( int i = 0; i < 4; i++ ) {
            hash.addDouble(x[i]);
        }
    }

    // 3. Assert
    EXPECT_EQ(hash.getHash(), 0x6a3d30959fa67f42uLL);
}

TEST(HaltonTest, given_invalidDimension_when_constructed_then_fatalError) {
    // 1. Arrange
    Logger::setWithSystemExit(false);
    Logger::setWithFatalExceptions(true);

    // 2. Action and 3. Assert
    EXPECT_THROW(Halton(0), VSDKFatalException);
    EXPECT_THROW(Halton(MAXIMUM_DIMENSION + 1), VSDKFatalException);
}

/**
Edge indices, from the definition: index 0 is the origin; index b^k has the
single digit 1 at position k, so it gives b^-(k+1); the largest index
2^32 - 1 has 32 binary digits 1, so in base 2 it gives 1 - 2^-32, and
every coordinate stays below 1
*/
TEST(HaltonTest, given_edgeIndices_when_coordinatesRequested_then_matchRadicalInverseDefinition) {
    // 1. Arrange
    const Halton halton(MAXIMUM_DIMENSION);
    const unsigned largest = 4294967295u;

    for ( int i = 0; i < MAXIMUM_DIMENSION; i++ ) {
        const unsigned b = FIRST_PRIMES[i];

        // 2. Action and 3. Assert
        EXPECT_EQ(halton.getCoordinate(0, i), 0.0) << "base " << b;
        // b^(k+1) < 2^37 is an exact double, so 1 / b^(k+1) is rounded once
        for ( unsigned long long power = 1; power <= largest; power *= b ) {
            EXPECT_EQ(halton.getCoordinate(static_cast<unsigned>(power), i), 1.0 / static_cast<double>(power * b))
                << "base " << b << " index " << power;
        }
        EXPECT_LT(halton.getCoordinate(largest, i), 1.0) << "base " << b;
    }
    EXPECT_EQ(halton.getCoordinate(largest, 0), 1.0 - 1.0 / 4294967296.0);
}

/**
Van der Corput stratification of any aligned block: the b^k indices
j b^k .. (j + 1) b^k - 1 share the digits from position k up, so their
coordinates are the b^k multiples of b^-k plus one same offset below b^-k
*/
TEST(HaltonTest, given_everyBase_when_alignedBlockOfPowerOfBasePoints_then_oneInEachCell) {
    // 1. Arrange
    const Halton halton(MAXIMUM_DIMENSION);

    for ( int i = 0; i < MAXIMUM_DIMENSION; i++ ) {
        const unsigned b = halton.getBase(i);
        unsigned cells = 1;
        while ( cells * b <= 4096 ) {
            cells *= b;
        }
        const unsigned first = 123457u * cells;
        std::vector<int> hits(cells, 0);

        // 2. Action
        for ( unsigned index = first; index < first + cells; index++ ) {
            // The coordinate is h / b^K rounded once: a cell boundary is either
            // hit exactly (up to rounding) or missed by at least b^-K cells
            hits[static_cast<unsigned>(std::floor(halton.getCoordinate(index, i) * cells + 1.0e-9))]++;
        }

        // 3. Assert
        for ( unsigned c = 0; c < cells; c++ ) {
            ASSERT_EQ(hits[c], 1) << "base " << b << " cell " << c;
        }
    }
}

/**
[HALT1960]: the first 2^a 3^b points of the 2D sequence (bases 2 and 3) put
one point in each box [p 2^-a, (p + 1) 2^-a) x [q 3^-b, (q + 1) 3^-b): the
box of index n is given by n mod 2^a and n mod 3^b (Chinese remainder theorem)
*/
TEST(HaltonTest, given_firstTwoCoordinates_when_firstProductOfPowersPoints_then_oneInEachBox) {
    // 1. Arrange
    const Halton halton(2);

    for ( unsigned a = 0; a <= 5; a++ ) {
        for ( unsigned b = 0; b <= 3; b++ ) {
            const unsigned cells2 = 1u << a;
            unsigned cells3 = 1;
            for ( unsigned k = 0; k < b; k++ ) {
                cells3 *= 3;
            }
            std::vector<int> hits(cells2 * cells3, 0);

            // 2. Action
            for ( unsigned index = 0; index < cells2 * cells3; index++ ) {
                double x[2];
                halton.getPoint(index, x);
                const unsigned p = static_cast<unsigned>(std::floor(x[0] * cells2));
                const unsigned q = static_cast<unsigned>(std::floor(x[1] * cells3 + 1.0e-9));
                hits[p * cells3 + q]++;
            }

            // 3. Assert
            for ( unsigned c = 0; c < cells2 * cells3; c++ ) {
                ASSERT_EQ(hits[c], 1) << "2^" << a << " x 3^" << b << " box " << c;
            }
        }
    }
}

TEST(HaltonTest, given_dimensionBelowMaximum_when_pointRequested_then_onlyDimensionCoordinatesWritten) {
    for ( int dimension = 1; dimension < MAXIMUM_DIMENSION; dimension++ ) {
        // 1. Arrange
        const Halton halton(dimension);
        double x[MAXIMUM_DIMENSION];
        for ( int i = 0; i < MAXIMUM_DIMENSION; i++ ) {
            x[i] = -1.0;
        }

        // 2. Action
        halton.getPoint(12345, x);

        // 3. Assert
        for ( int i = 0; i < MAXIMUM_DIMENSION; i++ ) {
            EXPECT_EQ(x[i], i < dimension ? radicalInverseOracle(12345, FIRST_PRIMES[i]) : -1.0)
                << "dimension " << dimension << " coordinate " << i;
        }
    }
}

// When fatal errors neither exit nor throw, an invalid dimension gives the 1D sequence
TEST(HaltonTest, given_invalidDimension_when_fatalErrorReturns_then_dimensionOne) {
    // 1. Arrange
    Logger::setWithSystemExit(false);
    Logger::setWithFatalExceptions(false);
    const int dimensions[3] = {-1, 0, MAXIMUM_DIMENSION + 1};

    for ( int dimension : dimensions ) {
        // 2. Action
        const Halton halton(dimension);

        // 3. Assert
        EXPECT_EQ(halton.getDimension(), 1) << "dimension " << dimension;
    }
    Logger::setWithFatalExceptions(true);
}
