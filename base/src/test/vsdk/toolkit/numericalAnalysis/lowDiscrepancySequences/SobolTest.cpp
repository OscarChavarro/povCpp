#include <gtest/gtest.h>
#include <algorithm>
#include <utility>
#include <vector>
#include "vsdk/toolkit/common/VSDKFatalException.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/numericalAnalysis/CharacterizationHash.h"
#include "vsdk/toolkit/numericalAnalysis/lowDiscrepancySequences/Sobol.h"

namespace {

// Documented limits: 5 dimensions, 30 bits, 65 leading points dropped
const int MAXIMUM_DIMENSION = 5;
const int NUMBER_OF_BITS = 30;
const int SKIP = 64;

const SobolDirectionNumbers BOTH_SETS[2] = {SobolDirectionNumbers::RENDERPARK, SobolDirectionNumbers::BRATLEY_FOX_JOE_KUO};

/**
Point of the sequence from the definition [SOBO1967], [BRAT1988], [JOE2003]:
for the primitive polynomial x^d + a_1 x^(d-1) + ... + a_(d-1) x + 1 of
coordinate i, m_1..m_d are the initial values of the set and
  m_j = 2 a_1 m_(j-1) xor 4 a_2 m_(j-2) xor ... xor 2^(d-1) a_(d-1) m_(j-d+1)
        xor 2^d m_(j-d) xor m_(j-d);
a coordinate of degree 0 has every m_j = 1. Coordinate i is the xor of
m_j 2^-j over the 1 bits j of the Gray code of the index seed + 65.
The polynomials and initial values are written here from [BRAT1988] and the
Algorithm 659 data (POLY, VINIT), independently of the generator's tables
*/
class SobolOracle {
  public:
    SobolOracle(int dimension, SobolDirectionNumbers set): dimension(dimension), oddIntegers() {
        // RENDERPARK: x + 1, x^2 + x + 1, x^3 + x + 1, x^4 + x + 1, x^5 + x^2 + 1, all m_k = 1.
        // BRATLEY_FOX_JOE_KUO: all-ones coordinate, then x + 1, x^2 + x + 1,
        // x^3 + x + 1, x^3 + x^2 + 1 with VINIT rows (1), (1, 1), (1, 3, 7), (1, 1, 5).
        // interior[i][k - 1] is a_k, the coefficient of x^(d - k)
        const bool renderPark = set == SobolDirectionNumbers::RENDERPARK;
        const int degreeRenderPark[MAXIMUM_DIMENSION] = {1, 2, 3, 4, 5};
        const int interiorRenderPark[MAXIMUM_DIMENSION][4] = {{0}, {1}, {0, 1}, {0, 0, 1}, {0, 0, 1, 0}};
        const int degreeBratleyFox[MAXIMUM_DIMENSION] = {0, 1, 2, 3, 3};
        const int interiorBratleyFox[MAXIMUM_DIMENSION][4] = {{0}, {0}, {1}, {0, 1}, {1, 0}};
        const long long initialBratleyFox[MAXIMUM_DIMENSION][5] = {{0}, {1}, {1, 1}, {1, 3, 7}, {1, 1, 5}};
        for ( int i = 0; i < dimension; i++ ) {
            const int d = renderPark ? degreeRenderPark[i] : degreeBratleyFox[i];
            for ( int j = 1; j <= NUMBER_OF_BITS; j++ ) {
                if ( d == 0 ) {
                    oddIntegers[i][j] = 1;
                    continue;
                }
                if ( j <= d ) {
                    oddIntegers[i][j] = renderPark ? 1 : initialBratleyFox[i][j - 1];
                    continue;
                }
                long long value = oddIntegers[i][j - d] ^ (oddIntegers[i][j - d] << d);
                for ( int k = 1; k < d; k++ ) {
                    if ( renderPark ? interiorRenderPark[i][k - 1] : interiorBratleyFox[i][k - 1] ) {
                        value ^= oddIntegers[i][j - k] << k;
                    }
                }
                oddIntegers[i][j] = value;
            }
        }
    }

    long long getM(int i, int j) const {
        return oddIntegers[i][j];
    }

    void point(int seed, double x[]) const {
        const unsigned n = static_cast<unsigned>(seed) + SKIP + 1;
        const unsigned gray = n ^ (n >> 1);
        for ( int i = 0; i < dimension; i++ ) {
            // Fixed point with NUMBER_OF_BITS fraction bits: m_j 2^-j = m_j 2^(B - j) / 2^B
            long long sum = 0;
            for ( int j = 1; j <= NUMBER_OF_BITS; j++ ) {
                if ( (gray >> (j - 1)) & 1 ) {
                    sum ^= oddIntegers[i][j] << (NUMBER_OF_BITS - j);
                }
            }
            x[i] = static_cast<double>(sum) / static_cast<double>(1LL << NUMBER_OF_BITS);
        }
    }

    /**
    Coordinate i of the natural-order point of index g, before the Gray code
    ordering: the xor of m_j 2^-j over the 1 bits j of g, as an integer with
    NUMBER_OF_BITS fraction bits
    */
    long long naturalOrderCoordinate(int i, unsigned g) const {
        long long sum = 0;
        for ( int j = 1; j <= NUMBER_OF_BITS; j++ ) {
            if ( (g >> (j - 1)) & 1 ) {
                sum ^= oddIntegers[i][j] << (NUMBER_OF_BITS - j);
            }
        }
        return sum;
    }

  private:
    int dimension;
    // m_j, the odd integers of the direction numbers v_j = m_j / 2^j
    long long oddIntegers[MAXIMUM_DIMENSION][NUMBER_OF_BITS + 1];
};

/**
Two seeds whose indices seed + 65 have Gray codes that differ only in bit
j - 1: a base index of 128 (Gray code 192) and the index whose Gray code is
192 xor 2^(j - 1), j = 1 .. 7. Both seeds are nonnegative
*/
void
seedsDifferingInGrayBit(int j, int *seed1, int *seed2) {
    const unsigned baseIndex = 128;
    const unsigned grayCode = (baseIndex ^ (baseIndex >> 1)) ^ (1u << (j - 1));
    // Inverse Gray code: prefix xor of the bits from the top
    unsigned index = 0;
    for ( unsigned g = grayCode; g != 0; g >>= 1 ) {
        index ^= g;
    }
    *seed1 = static_cast<int>(baseIndex) - SKIP - 1;
    *seed2 = static_cast<int>(index) - SKIP - 1;
}

// Coordinate in [0, 1) as an integer with NUMBER_OF_BITS fraction bits (exact)
long long
toInteger(double x) {
    return static_cast<long long>(x * static_cast<double>(1LL << NUMBER_OF_BITS));
}

}

TEST(SobolTest, given_everyDimensionAndSet_when_constructed_then_gettersDescribeTheSequence) {
    for ( SobolDirectionNumbers set : BOTH_SETS ) {
        for ( int dimension = 1; dimension <= MAXIMUM_DIMENSION; dimension++ ) {
            // 1. Arrange and 2. Action
            const Sobol sobol(dimension, set);

            // 3. Assert
            EXPECT_EQ(sobol.getDimension(), dimension);
            EXPECT_EQ(sobol.getDirectionNumberSet(), set);
            EXPECT_EQ(sobol.getSkip(), SKIP);
            EXPECT_EQ(sobol.getMaximumSeed(), (1 << NUMBER_OF_BITS) - 1 - SKIP - 1);
        }
    }
}

TEST(SobolTest, given_eachSet_when_pointsGenerated_then_matchRecurrenceDefinition) {
    for ( SobolDirectionNumbers set : BOTH_SETS ) {
        // 1. Arrange
        const Sobol sobol(MAXIMUM_DIMENSION, set);
        const SobolOracle oracle(MAXIMUM_DIMENSION, set);
        std::vector<int> seeds;
        for ( int seed = 0; seed < 100000; seed++ ) {
            seeds.push_back(seed);
        }
        for ( int seed = sobol.getMaximumSeed() - 1000; seed <= sobol.getMaximumSeed(); seed++ ) {
            seeds.push_back(seed);
        }

        for ( int seed : seeds ) {
            // 2. Action
            double x[MAXIMUM_DIMENSION];
            double expected[MAXIMUM_DIMENSION];
            sobol.getPoint(seed, x);
            oracle.point(seed, expected);

            // 3. Assert
            for ( int i = 0; i < MAXIMUM_DIMENSION; i++ ) {
                ASSERT_EQ(x[i], expected[i]) << "set " << static_cast<int>(set) << " seed " << seed << " coordinate " << i;
            }
        }
    }
}

/**
Points whose Gray code indices differ only in bit j - 1 differ, in each
coordinate, by the direction number m_j 2^-j (xor of the fraction bits).
RenderPark set, first coordinate: polynomial x + 1 with m_1 = 1 gives
m = 1, 3, 5, 15, 17, 51 (the Pascal triangle mod 2)
*/
TEST(SobolTest, given_renderParkSet_when_grayCodesDifferInOneBit_then_directionNumbersOfPolynomialXPlus1) {
    // 1. Arrange
    const Sobol sobol(1, SobolDirectionNumbers::RENDERPARK);
    const long long expected[6] = {1, 3, 5, 15, 17, 51};

    for ( int j = 1; j <= 6; j++ ) {
        // 2. Action
        int seed1;
        int seed2;
        seedsDifferingInGrayBit(j, &seed1, &seed2);
        ASSERT_GE(seed1, 0);
        ASSERT_GE(seed2, 0);
        double x1[1];
        double x2[1];
        sobol.getPoint(seed1, x1);
        sobol.getPoint(seed2, x2);

        // 3. Assert
        EXPECT_EQ(toInteger(x1[0]) ^ toInteger(x2[0]), expected[j - 1] << (NUMBER_OF_BITS - j)) << "m_" << j;
    }
}

/**
[BRAT1988] section 2, worked example with the polynomial x^3 + x + 1 and
m_1, m_2, m_3 = 1, 3, 7: the recurrence gives m_4 = 5 and m_5 = 7 (v_4 =
0.0101, v_5 = 0.00111 in binary). In the Bratley-Fox set that polynomial is
coordinate 4
*/
TEST(SobolTest, given_bratleyFoxSet_when_directionNumbersOfX3PlusXPlus1_then_matchWorkedExample) {
    // 1. Arrange
    const Sobol sobol(4, SobolDirectionNumbers::BRATLEY_FOX_JOE_KUO);
    const long long expected[5] = {1, 3, 7, 5, 7};

    for ( int j = 1; j <= 5; j++ ) {
        // 2. Action
        int seed1;
        int seed2;
        seedsDifferingInGrayBit(j, &seed1, &seed2);
        ASSERT_GE(seed1, 0);
        ASSERT_GE(seed2, 0);
        double x1[4];
        double x2[4];
        sobol.getPoint(seed1, x1);
        sobol.getPoint(seed2, x2);

        // 3. Assert
        EXPECT_EQ(toInteger(x1[3]) ^ toInteger(x2[3]), expected[j - 1] << (NUMBER_OF_BITS - j)) << "m_" << j;
    }
    // The oracle's recurrence gives the same numbers, for every j
    const SobolOracle oracle(4, SobolDirectionNumbers::BRATLEY_FOX_JOE_KUO);
    for ( int j = 1; j <= 5; j++ ) {
        EXPECT_EQ(oracle.getM(3, j), expected[j - 1]) << "m_" << j;
    }
}

// The first coordinate of the Bratley-Fox set (every m_j = 1) is the van der
// Corput sequence of the Gray code index
TEST(SobolTest, given_bratleyFoxSet_when_firstCoordinate_then_radicalInverseOfGrayIndex) {
    // 1. Arrange
    const Sobol sobol(1, SobolDirectionNumbers::BRATLEY_FOX_JOE_KUO);

    for ( int seed = 0; seed < 100000; seed++ ) {
        // 2. Action
        double x[1];
        sobol.getPoint(seed, x);

        // 3. Assert
        const unsigned n = static_cast<unsigned>(seed) + SKIP + 1;
        unsigned gray = n ^ (n >> 1);
        double expected = 0.0;
        double f = 0.5;
        for ( int k = 0; k < NUMBER_OF_BITS; k++, gray >>= 1, f *= 0.5 ) {
            expected += (gray & 1) * f;
        }
        ASSERT_EQ(x[0], expected) << "seed " << seed;
    }
}

/**
Sobol sequences are (t, s)-sequences in base 2: every aligned block of 2^k
points has one point in each of the 2^k cells of each 1D projection
*/
TEST(SobolTest, given_eachSetAndCoordinate_when_alignedBlockOfPoints_then_oneInEachCell) {
    for ( SobolDirectionNumbers set : BOTH_SETS ) {
        // 1. Arrange
        const Sobol sobol(MAXIMUM_DIMENSION, set);
        const int n = 1024;
        // Index seed + SKIP + 1 multiple of n
        const int firstSeed = n - SKIP - 1;

        for ( int i = 0; i < MAXIMUM_DIMENSION; i++ ) {
            std::vector<int> hits(n, 0);

            // 2. Action
            for ( int seed = firstSeed; seed < firstSeed + n; seed++ ) {
                double x[MAXIMUM_DIMENSION];
                sobol.getPoint(seed, x);
                hits[static_cast<int>(x[i] * n)]++;
            }

            // 3. Assert
            for ( int c = 0; c < n; c++ ) {
                ASSERT_EQ(hits[c], 1) << "set " << static_cast<int>(set) << " coordinate " << i << " cell " << c;
            }
        }
    }
}

TEST(SobolTest, given_eachSet_when_pointsGenerated_then_allInUnitInterval) {
    for ( SobolDirectionNumbers set : BOTH_SETS ) {
        // 1. Arrange
        const Sobol sobol(MAXIMUM_DIMENSION, set);
        double x[MAXIMUM_DIMENSION];

        for ( int seed = 0; seed < 100000; seed++ ) {
            // 2. Action
            sobol.getPoint(seed, x);

            // 3. Assert
            for ( int i = 0; i < MAXIMUM_DIMENSION; i++ ) {
                ASSERT_GE(x[i], 0.0);
                ASSERT_LT(x[i], 1.0);
            }
        }
    }
}

// Hashes of the first 200000 points from the static implementation before its immutable
// redesign (RenderPark, 2026), which always used the RenderPark set
TEST(SobolTest, given_renderParkSet_when_pointsHashed_then_matchPreRedesignOutput) {
    const unsigned long long expected[MAXIMUM_DIMENSION] = {
        0xb27eb5f7c5c0cf46uLL, 0xeeec986d777c1ffeuLL, 0x2c2e2e658975096euLL, 0xf95de14ff2e729b4uLL, 0xf69f1a41813040e7uLL
    };
    for ( int dimension = 1; dimension <= MAXIMUM_DIMENSION; dimension++ ) {
        // 1. Arrange
        const Sobol sobol(dimension, SobolDirectionNumbers::RENDERPARK);
        CharacterizationHash hash;
        double x[MAXIMUM_DIMENSION];

        // 2. Action
        for ( int seed = 0; seed < 200000; seed++ ) {
            sobol.getPoint(seed, x);
            for ( int i = 0; i < dimension; i++ ) {
                hash.addDouble(x[i]);
            }
        }

        // 3. Assert
        EXPECT_EQ(hash.getHash(), expected[dimension - 1]) << "dimension " << dimension;
    }
}

// Fixed bug: seeds up to 2^31 - 66 were accepted, but an index of 2^30 or
// more reads a direction number past the NUMBER_OF_BITS of each coordinate
TEST(SobolTest, given_maximumSeed_when_indexComputed_then_fitsNumberOfBits) {
    // 1. Arrange and 2. Action
    const Sobol sobol(1, SobolDirectionNumbers::RENDERPARK);
    const long long lastIndex = static_cast<long long>(sobol.getMaximumSeed()) + sobol.getSkip() + 1;

    // 3. Assert
    EXPECT_EQ(lastIndex, (1LL << NUMBER_OF_BITS) - 1);
}

TEST(SobolTest, given_invalidDimension_when_constructed_then_fatalError) {
    // 1. Arrange
    Logger::setWithSystemExit(false);
    Logger::setWithFatalExceptions(true);

    // 2. Action and 3. Assert
    for ( SobolDirectionNumbers set : BOTH_SETS ) {
        EXPECT_THROW(Sobol(0, set), VSDKFatalException);
        EXPECT_THROW(Sobol(MAXIMUM_DIMENSION + 1, set), VSDKFatalException);
    }
}

TEST(SobolTest, given_seedOutsideRange_when_pointRequested_then_fatalError) {
    // 1. Arrange
    Logger::setWithSystemExit(false);
    Logger::setWithFatalExceptions(true);
    const Sobol sobol(2, SobolDirectionNumbers::BRATLEY_FOX_JOE_KUO);
    double x[2];

    // 2. Action and 3. Assert
    EXPECT_THROW(sobol.getPoint(-1, x), VSDKFatalException);
    EXPECT_NO_THROW(sobol.getPoint(sobol.getMaximumSeed(), x));
    EXPECT_THROW(sobol.getPoint(sobol.getMaximumSeed() + 1, x), VSDKFatalException);
}

namespace {

/**
True when the 2^m points, coordinates as integers with NUMBER_OF_BITS
fraction bits, form a (t, m, 2)-net in base 2: every elementary interval
[p 2^-d1, (p + 1) 2^-d1) x [q 2^-d2, (q + 1) 2^-d2) with d1 + d2 = m - t
holds exactly 2^t points
*/
bool
isNet(const std::vector<std::pair<long long, long long>> &points, int numberOfBits, int m, int t) {
    const int q = m - t;
    for ( int d1 = 0; d1 <= q; d1++ ) {
        const int d2 = q - d1;
        std::vector<int> hits(static_cast<size_t>(1) << q, 0);
        for ( const std::pair<long long, long long> &p : points ) {
            hits[static_cast<size_t>(((p.first >> (numberOfBits - d1)) << d2) | (p.second >> (numberOfBits - d2)))]++;
        }
        for ( int count : hits ) {
            if ( count != (1 << t) ) {
                return false;
            }
        }
    }
    return true;
}

/**
Coordinates 0 and 1 of the aligned blocks of 2^m points, m = 1 .. 10, whose
indices seed + 65 are j 2^m .. (j + 1) 2^m - 1: the first block past the
skipped points, the next one, and one near 2^29
*/
std::vector<std::vector<std::pair<long long, long long>>>
alignedBlocksOfFirstTwoCoordinates(const Sobol &sobol, std::vector<int> &mOfBlock) {
    std::vector<std::vector<std::pair<long long, long long>>> blocks;
    for ( int m = 1; m <= 10; m++ ) {
        const long long size = 1LL << m;
        const long long firstAligned = (SKIP + 1 + size - 1) / size * size;
        const long long starts[3] = {firstAligned, firstAligned + size, (1LL << 29) + 3 * size};
        for ( long long start : starts ) {
            std::vector<std::pair<long long, long long>> points;
            for ( long long index = start; index < start + size; index++ ) {
                double x[2];
                sobol.getPoint(static_cast<int>(index - SKIP - 1), x);
                points.push_back(std::make_pair(toInteger(x[0]), toInteger(x[1])));
            }
            blocks.push_back(points);
            mOfBlock.push_back(m);
        }
    }
    return blocks;
}

}

/**
Antonov-Saleev [ANTO1979], [BRAT1988]: in Gray code order, consecutive
points differ in one direction number, the one of the lowest 0 bit c of
the index n = seed + 65 (n and n + 1 have Gray codes that differ in bit c):
x(n + 1) = x(n) xor m_c 2^-c
*/
TEST(SobolTest, given_consecutiveSeeds_when_pointsCompared_then_differByOneDirectionNumber) {
    for ( SobolDirectionNumbers set : BOTH_SETS ) {
        // 1. Arrange
        const Sobol sobol(MAXIMUM_DIMENSION, set);
        const SobolOracle oracle(MAXIMUM_DIMENSION, set);
        std::vector<int> seeds;
        for ( int seed = 0; seed < 70000; seed++ ) {
            seeds.push_back(seed);
        }
        for ( int seed = sobol.getMaximumSeed() - 1000; seed < sobol.getMaximumSeed(); seed++ ) {
            seeds.push_back(seed);
        }

        for ( int seed : seeds ) {
            // 2. Action
            double x[MAXIMUM_DIMENSION];
            double next[MAXIMUM_DIMENSION];
            sobol.getPoint(seed, x);
            sobol.getPoint(seed + 1, next);

            // 3. Assert
            const unsigned n = static_cast<unsigned>(seed) + SKIP + 1;
            int c = 1;
            while ( (n >> (c - 1)) & 1 ) {
                c++;
            }
            for ( int i = 0; i < MAXIMUM_DIMENSION; i++ ) {
                ASSERT_EQ(toInteger(next[i]) ^ toInteger(x[i]), oracle.getM(i, c) << (NUMBER_OF_BITS - c))
                    << "set " << static_cast<int>(set) << " seed " << seed << " coordinate " << i;
            }
        }
    }
}

/**
The Gray code g(n) = n xor (n >> 1) maps the aligned block of indices
j 2^m .. (j + 1) 2^m - 1 onto the aligned block of g(j): the Gray code
order only permutes the points of each block of the natural order
*/
TEST(SobolTest, given_alignedBlock_when_grayCodeOrdered_then_sameSetAsNaturalOrderBlock) {
    for ( SobolDirectionNumbers set : BOTH_SETS ) {
        // 1. Arrange
        const Sobol sobol(MAXIMUM_DIMENSION, set);
        const SobolOracle oracle(MAXIMUM_DIMENSION, set);
        const int m = 9;
        const unsigned size = 1u << m;
        const unsigned blocks[3] = {1, 2, 77777};

        for ( unsigned j : blocks ) {
            std::vector<std::vector<long long>> grayOrder;
            std::vector<std::vector<long long>> naturalOrder;
            const unsigned grayBlock = j ^ (j >> 1);

            // 2. Action
            for ( unsigned r = 0; r < size; r++ ) {
                double x[MAXIMUM_DIMENSION];
                sobol.getPoint(static_cast<int>(j * size + r) - SKIP - 1, x);
                std::vector<long long> gray;
                std::vector<long long> natural;
                for ( int i = 0; i < MAXIMUM_DIMENSION; i++ ) {
                    gray.push_back(toInteger(x[i]));
                    natural.push_back(oracle.naturalOrderCoordinate(i, grayBlock * size + r));
                }
                grayOrder.push_back(gray);
                naturalOrder.push_back(natural);
            }
            std::sort(grayOrder.begin(), grayOrder.end());
            std::sort(naturalOrder.begin(), naturalOrder.end());

            // 3. Assert
            EXPECT_EQ(grayOrder, naturalOrder) << "set " << static_cast<int>(set) << " block " << j;
        }
    }
}

/**
The first two coordinates of the Bratley-Fox set are the van der Corput
sequence (every m_j = 1) and the one of x + 1 (the Pascal matrix mod 2),
the 2D Faure sequence in base 2: every aligned block of 2^m points is a
(0, m, 2)-net, t = 0 being the smallest possible
*/
TEST(SobolTest, given_bratleyFoxSet_when_alignedBlocksOfFirstTwoCoordinates_then_zeroMNets) {
    // 1. Arrange
    const Sobol sobol(2, SobolDirectionNumbers::BRATLEY_FOX_JOE_KUO);
    std::vector<int> mOfBlock;

    // 2. Action
    const std::vector<std::vector<std::pair<long long, long long>>> blocks = alignedBlocksOfFirstTwoCoordinates(sobol, mOfBlock);

    // 3. Assert
    for ( size_t b = 0; b < blocks.size(); b++ ) {
        EXPECT_TRUE(isNet(blocks[b], NUMBER_OF_BITS, mOfBlock[b], 0)) << "block " << b << " m " << mOfBlock[b];
    }
}

/**
The first two coordinates of the RenderPark set use x + 1 and x^2 + x + 1
with every initial m_k = 1: measured on aligned blocks of 2^m points,
m = 1 .. 10, the smallest t for which all of them are (t, m, 2)-nets is
t = 1 (the Sobol' bound for these degrees, (1 - 1) + (2 - 1)); some blocks
are not (0, m, 2)-nets
*/
TEST(SobolTest, given_renderParkSet_when_alignedBlocksOfFirstTwoCoordinates_then_oneMNetsButNotAllZeroMNets) {
    // 1. Arrange
    const Sobol sobol(2, SobolDirectionNumbers::RENDERPARK);
    std::vector<int> mOfBlock;

    // 2. Action
    const std::vector<std::vector<std::pair<long long, long long>>> blocks = alignedBlocksOfFirstTwoCoordinates(sobol, mOfBlock);

    // 3. Assert
    int zeroNets = 0;
    for ( size_t b = 0; b < blocks.size(); b++ ) {
        EXPECT_TRUE(isNet(blocks[b], NUMBER_OF_BITS, mOfBlock[b], 1)) << "block " << b << " m " << mOfBlock[b];
        zeroNets += isNet(blocks[b], NUMBER_OF_BITS, mOfBlock[b], 0) ? 1 : 0;
    }
    EXPECT_LT(zeroNets, static_cast<int>(blocks.size()));
}

// When fatal errors neither exit nor throw, an invalid dimension gives the 1D sequence
TEST(SobolTest, given_invalidDimension_when_fatalErrorReturns_then_dimensionOne) {
    // 1. Arrange
    Logger::setWithSystemExit(false);
    Logger::setWithFatalExceptions(false);
    const int dimensions[3] = {-1, 0, MAXIMUM_DIMENSION + 1};

    for ( SobolDirectionNumbers set : BOTH_SETS ) {
        const SobolOracle oracle(1, set);
        for ( int dimension : dimensions ) {
            // 2. Action
            const Sobol sobol(dimension, set);
            double x[1];
            double expected[1];
            sobol.getPoint(4321, x);
            oracle.point(4321, expected);

            // 3. Assert
            EXPECT_EQ(sobol.getDimension(), 1) << "dimension " << dimension;
            EXPECT_EQ(x[0], expected[0]) << "dimension " << dimension;
        }
    }
    Logger::setWithFatalExceptions(true);
}

// When fatal errors neither exit nor throw, a seed outside [0, getMaximumSeed()] leaves the point unchanged
TEST(SobolTest, given_seedOutsideRange_when_fatalErrorReturns_then_pointUnchanged) {
    // 1. Arrange
    Logger::setWithSystemExit(false);
    Logger::setWithFatalExceptions(false);
    const Sobol sobol(2, SobolDirectionNumbers::RENDERPARK);
    double x[2] = {-1.0, -2.0};

    // 2. Action
    sobol.getPoint(-1, x);
    sobol.getPoint(sobol.getMaximumSeed() + 1, x);
    Logger::setWithFatalExceptions(true);

    // 3. Assert
    EXPECT_EQ(x[0], -1.0);
    EXPECT_EQ(x[1], -2.0);
}
