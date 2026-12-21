#ifndef __NIEDERREITER_TEST_SUPPORT__
#define __NIEDERREITER_TEST_SUPPORT__

#include <gtest/gtest.h>
#include <vector>

/**
Checks shared by the tests of Niederreiter31 and Niederreiter63, written
from the definitions of [NIED1988], [BRAT1992] and the dyadic boxes of
NiederreiterCore::nextInRange, independently of the generator code
*/
template<typename Generator>
class NiederreiterTestSupport {
  public:
    using Index = typename Generator::Index;

    /** numberOfBits-bit radical inverse: bit k of n goes to bit numberOfBits - 1 - k */
    static Index mirroredBits(Index n, unsigned numberOfBits) {
        Index result = 0;
        for ( unsigned k = 0; k < numberOfBits; k++ ) {
            if ( (n >> k) & 1 ) {
                result |= static_cast<Index>(1) << (numberOfBits - 1 - k);
            }
        }
        return result;
    }

    /** 2^numberOfBits */
    static Index rangeSize(const Generator &generator) {
        return static_cast<Index>(1) << generator.getNumberOfBits();
    }

    /**
    True when the first two components lie in the dyadic box of
    getNextPointInRange: the nmsb most significant bits of component 0 are
    those of the radical inverse of msb1, and those of component 1 are rmsb2
    */
    static bool inBox(const Index point[], unsigned numberOfBits, int nmsb, Index msb1, Index rmsb2) {
        if ( nmsb == 0 ) {
            return true;
        }
        const unsigned shift = numberOfBits - static_cast<unsigned>(nmsb);
        const Index mask = (static_cast<Index>(1) << nmsb) - 1;
        return (point[0] >> shift) == (mirroredBits(msb1 & mask, numberOfBits) >> shift) && (point[1] >> shift) == (rmsb2 >> shift);
    }

    /**
    For every box of up to nmsb = 4 bits and several start indices, in both
    directions: the point found lies in the box, equals getPoint of the index
    returned, and no index between the start and it has a point in the box
    */
    static void checkRangeSearch(const Generator &generator) {
        const unsigned bits = generator.getNumberOfBits();
        for ( int nmsb = 0; nmsb <= 4; nmsb++ ) {
            const Index cells = static_cast<Index>(1) << (2 * nmsb);
            for ( Index cell = 0; cell < cells; cell += 1 + cells / 16 ) {
                const Index msb1 = cell & ((static_cast<Index>(1) << nmsb) - 1);
                const Index rmsb2 = nmsb ? (cell >> nmsb) << (bits - nmsb) : 0;
                for ( Index start = 5000; start < 200000; start += 48611 ) {
                    for ( int direction = -1; direction <= 1; direction += 2 ) {
                        Index index = start;
                        typename Generator::Point point;
                        ASSERT_TRUE(generator.getNextPointInRange(&index, direction, nmsb, msb1, rmsb2, point));
                        ASSERT_TRUE(inBox(point, bits, nmsb, msb1, rmsb2)) << "nmsb " << nmsb << " cell " << cell;
                        typename Generator::Point expected;
                        generator.getPoint(index, expected);
                        for ( unsigned c = 0; c < generator.getDimension(); c++ ) {
                            ASSERT_EQ(point[c], expected[c]);
                        }
                        const Index first = direction > 0 ? start : index + 1;
                        const Index last = direction > 0 ? index : start + 1;
                        if ( direction > 0 ) {
                            ASSERT_GE(index, start);
                        } else {
                            ASSERT_LE(index, start);
                        }
                        for ( Index skipped = first; skipped < last; skipped++ ) {
                            typename Generator::Point other;
                            generator.getPoint(skipped, other);
                            ASSERT_FALSE(inBox(other, bits, nmsb, msb1, rmsb2))
                                << "index " << skipped << " in the box was skipped, nmsb " << nmsb << " cell " << cell
                                << " start " << start << " direction " << direction;
                        }
                    }
                }
            }
        }
    }

    /** Each component alone: an aligned block of 2^k points has one point in each of 2^k cells */
    static void checkComponentStratification(const Generator &generator) {
        const unsigned k = 10;
        const Index n = static_cast<Index>(1) << k;
        // The skip is a multiple of n, so index 0 starts an aligned block
        ASSERT_EQ(generator.getSkip() % n, static_cast<Index>(0));
        for ( unsigned c = 0; c < generator.getDimension(); c++ ) {
            std::vector<int> hits(n, 0);
            for ( Index index = 0; index < n; index++ ) {
                typename Generator::Point point;
                generator.getPoint(index, point);
                hits[point[c] >> (generator.getNumberOfBits() - k)]++;
            }
            for ( Index cell = 0; cell < n; cell++ ) {
                ASSERT_EQ(hits[cell], 1) << "component " << c << " cell " << cell;
            }
        }
    }

    /**
    The folded point lies in the standard triangle (u + v <= 2^NBITS) and
    its bit 0 is 1, so it is not on a cell boundary (folding mirrors the
    lower bits, which turns the 01 set first into 11); points whose
    coordinates have no common 1 bit above bit 0 are already in the triangle
    and keep their coordinates, with the two lowest bits set to 01
    */
    static void checkFolding(const Generator &generator, Index multiplier1, Index multiplier2) {
        const Index size = rangeSize(generator);
        for ( Index n = 0; n < 100000; n++ ) {
            Index u = (n * multiplier1) & (size - 1);
            Index v = (n * multiplier2) & (size - 1);
            const Index u01 = (u & ~static_cast<Index>(3)) | 1;
            const Index v01 = (v & ~static_cast<Index>(3)) | 1;
            const bool alreadyInside = ((u01 & v01) & ~static_cast<Index>(1)) == 0;
            generator.foldSample(&u, &v);
            ASSERT_EQ(u & 1, static_cast<Index>(1));
            ASSERT_EQ(v & 1, static_cast<Index>(1));
            ASSERT_LE(static_cast<unsigned long long>(u) + static_cast<unsigned long long>(v),
                      static_cast<unsigned long long>(size)) << "n " << n;
            if ( alreadyInside ) {
                ASSERT_EQ(u, u01);
                ASSERT_EQ(v, v01);
            }
        }
    }

    /**
    True when the first two components of the points form a (t, m, 2)-net in
    base 2: every elementary interval [p 2^-d1, (p + 1) 2^-d1) x
    [q 2^-d2, (q + 1) 2^-d2) with d1 + d2 = m - t holds exactly 2^t points
    */
    static bool isNet(const std::vector<std::vector<Index>> &points, unsigned numberOfBits, unsigned m, unsigned t) {
        const unsigned q = m - t;
        for ( unsigned d1 = 0; d1 <= q; d1++ ) {
            const unsigned d2 = q - d1;
            std::vector<int> hits(static_cast<size_t>(1) << q, 0);
            for ( const std::vector<Index> &p : points ) {
                // A shift by the full width is undefined: 0 bits give cell 0
                const Index cell1 = d1 ? p[0] >> (numberOfBits - d1) : 0;
                const Index cell2 = d2 ? p[1] >> (numberOfBits - d2) : 0;
                hits[static_cast<size_t>((cell1 << d2) | cell2)]++;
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
    [NIED1988]: a base-2 Niederreiter sequence is a (t, s)-sequence, so every
    aligned block of 2^m points, m > t, is a (t, m, s)-net. Its first two
    components use the polynomials x (identity matrix: the van der Corput
    sequence) and x + 1 (the Pascal matrix mod 2), so in 2D t = 0: checked
    for m = 1 .. 12 on the blocks starting at index 0 (the skip is a multiple
    of 2^12), at 5 2^m and at farStart
    */
    static void checkFirstTwoComponentsAreZeroMNets(const Generator &generator, Index farStart) {
        ASSERT_EQ(generator.getSkip() % (static_cast<Index>(1) << 12), static_cast<Index>(0));
        for ( unsigned m = 1; m <= 12; m++ ) {
            const Index size = static_cast<Index>(1) << m;
            const Index starts[3] = {0, 5 * size, farStart};
            for ( Index start : starts ) {
                std::vector<std::vector<Index>> points;
                for ( Index index = start; index < start + size; index++ ) {
                    typename Generator::Point point;
                    generator.getPoint(index, point);
                    points.push_back(std::vector<Index>(point, point + 2));
                }
                ASSERT_TRUE(isNet(points, generator.getNumberOfBits(), m, 0)) << "m " << m << " start " << start;
            }
        }
    }

    /**
    Sequential definition of a digital sequence without Gray code [BRAT1992]:
    the point of the unskipped index i is the xor of the columns c_k of the
    generator matrices over the 1 bits k of i, so going from i to i + 1,
    which flips the trailing 1 bits of i and the 0 above them, xors the
    columns of those bits. The columns are read once through single-bit
    unskipped indices (the skip is a power of 2, its bit s apart):
    c_s = P(0), c_k = P(2^k) xor P(0) for k < s, c_k = P(2^k - skip) for k > s.
    The walk starts from the xor of the columns of start + skip, and every
    point is compared with the random access getPoint
    */
    static void checkSequentialDefinition(const Generator &generator, Index start, Index count) {
        const unsigned bits = generator.getNumberOfBits();
        const Index skip = generator.getSkip();
        ASSERT_EQ(skip & (skip - 1), static_cast<Index>(0));
        std::vector<std::vector<Index>> columns(bits, std::vector<Index>(4, 0));
        typename Generator::Point origin;
        generator.getPoint(0, origin);
        for ( unsigned k = 0; k < bits; k++ ) {
            const Index bit = static_cast<Index>(1) << k;
            typename Generator::Point point;
            if ( bit < skip ) {
                generator.getPoint(bit, point);
                for ( unsigned c = 0; c < 4; c++ ) {
                    columns[k][c] = point[c] ^ origin[c];
                }
            } else {
                generator.getPoint(bit - skip, point);
                for ( unsigned c = 0; c < 4; c++ ) {
                    columns[k][c] = point[c];
                }
            }
        }

        std::vector<Index> state(4, 0);
        const Index first = start + skip;
        for ( unsigned k = 0; k < bits; k++ ) {
            if ( (first >> k) & 1 ) {
                for ( unsigned c = 0; c < 4; c++ ) {
                    state[c] ^= columns[k][c];
                }
            }
        }
        for ( Index n = start; n < start + count; n++ ) {
            typename Generator::Point point;
            generator.getPoint(n, point);
            for ( unsigned c = 0; c < 4; c++ ) {
                ASSERT_EQ(point[c], state[c]) << "index " << n << " component " << c;
            }
            const Index i = n + skip;
            for ( unsigned k = 0; k < bits; k++ ) {
                for ( unsigned c = 0; c < 4; c++ ) {
                    state[c] ^= columns[k][c];
                }
                if ( ((i >> k) & 1) == 0 ) {
                    break;
                }
            }
        }
    }

    /**
    The generator matrix of component 1 (polynomial x + 1) is the Pascal
    matrix mod 2 [NIED1988], [BRAT1992]: bit k of the unskipped index i
    contributes binomial(k, j) mod 2 to the digit j of the component, the
    digit j being bit numberOfBits - 1 - j
    */
    static void checkSecondComponentIsPascalMatrixProduct(const Generator &generator, Index multiplier) {
        const unsigned bits = generator.getNumberOfBits();
        std::vector<std::vector<int>> pascal(bits, std::vector<int>(bits, 0));
        for ( unsigned k = 0; k < bits; k++ ) {
            pascal[k][0] = 1;
            for ( unsigned j = 1; j <= k; j++ ) {
                pascal[k][j] = (pascal[k - 1][j - 1] + pascal[k - 1][j]) % 2;
            }
        }
        // Column k: the digits binomial(k, j) mod 2 of bit k of the index
        std::vector<Index> column(bits, 0);
        for ( unsigned k = 0; k < bits; k++ ) {
            for ( unsigned j = 0; j <= k; j++ ) {
                if ( pascal[k][j] ) {
                    column[k] |= static_cast<Index>(1) << (bits - 1 - j);
                }
            }
        }
        for ( Index n = 0; n < 100000; n++ ) {
            // Below 2^(bits - 1), so that the unskipped index fits in bits bits
            const Index index = n < 1000 ? n : (n * multiplier) & ((rangeSize(generator) >> 1) - 1);
            const Index i = index + generator.getSkip();
            Index expected = 0;
            for ( unsigned k = 0; k < bits; k++ ) {
                if ( (i >> k) & 1 ) {
                    expected ^= column[k];
                }
            }
            typename Generator::Point point;
            generator.getPoint(index, point);
            ASSERT_EQ(point[1], expected) << "index " << index;
        }
    }

    /**
    Folding keeps the dyadic stratification: at every level k = 1 .. 6, all
    points of one cell of the 2^k x 2^k grid fold into one same cell, and
    over the 4^k cells each cell (p, q) of the triangle receives 2 cells
    when p + q < 2^k - 1 (below the anti-diagonal), 1 cell when
    p + q = 2^k - 1 (on it, half inside the triangle) and none above it:
    the fold maps the square two to one onto the triangle
    */
    static void checkFoldingKeepsStratification(const Generator &generator, Index lowBitsMultiplier) {
        const unsigned bits = generator.getNumberOfBits();
        for ( unsigned k = 1; k <= 6; k++ ) {
            const Index cells = static_cast<Index>(1) << k;
            const Index lowMask = (static_cast<Index>(1) << (bits - k)) - 1;
            std::vector<int> received(static_cast<size_t>(cells * cells), 0);
            for ( Index p = 0; p < cells; p++ ) {
                for ( Index q = 0; q < cells; q++ ) {
                    Index target = 0;
                    for ( Index sample = 0; sample < 4; sample++ ) {
                        Index u = (p << (bits - k)) | ((sample * lowBitsMultiplier + p) & lowMask);
                        Index v = (q << (bits - k)) | ((sample * lowBitsMultiplier * 3 + q) & lowMask);
                        generator.foldSample(&u, &v);
                        const Index cell = ((u >> (bits - k)) << k) | (v >> (bits - k));
                        if ( sample == 0 ) {
                            target = cell;
                        }
                        ASSERT_EQ(cell, target) << "level " << k << " cell " << p << "," << q << " sample " << sample;
                    }
                    received[static_cast<size_t>(target)]++;
                }
            }
            for ( Index p = 0; p < cells; p++ ) {
                for ( Index q = 0; q < cells; q++ ) {
                    const int expected = p + q < cells - 1 ? 2 : (p + q == cells - 1 ? 1 : 0);
                    ASSERT_EQ(received[static_cast<size_t>(p * cells + q)], expected) << "level " << k << " cell " << p << "," << q;
                }
            }
        }
    }

    /**
    Past the end of the index range the search fails and leaves index and
    point as they were: upwards from the last index, downwards from index 0
    through a box with no point among the indices below
    */
    static void checkOverflow(const Generator &generator) {
        typename Generator::Point point = {11, 22, 33, 44};
        const Index last = rangeSize(generator) - generator.getSkip() - 2;
        Index index = last;
        EXPECT_FALSE(generator.getNextPointInRange(&index, +1, 1, 0, 0, point));
        EXPECT_EQ(index, last);
        EXPECT_EQ(point[0], static_cast<Index>(11));
        EXPECT_EQ(point[3], static_cast<Index>(44));

        bool failed = false;
        for ( Index cell = 0; cell < 256 && !failed; cell++ ) {
            const Index rmsb2 = cell << (generator.getNumberOfBits() - 8);
            index = 0;
            if ( !generator.getNextPointInRange(&index, -1, 8, 0, rmsb2, point) ) {
                failed = true;
                EXPECT_EQ(index, static_cast<Index>(0));
                EXPECT_EQ(point[1], static_cast<Index>(22));
            }
        }
        EXPECT_TRUE(failed);
    }
};

#endif
