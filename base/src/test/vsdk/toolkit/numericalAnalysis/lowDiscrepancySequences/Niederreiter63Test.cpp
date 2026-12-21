#include <gtest/gtest.h>
#include "vsdk/toolkit/numericalAnalysis/CharacterizationHash.h"
#include "vsdk/toolkit/numericalAnalysis/lowDiscrepancySequences/Niederreiter31.h"
#include "vsdk/toolkit/numericalAnalysis/lowDiscrepancySequences/Niederreiter63.h"
#include "vsdk/toolkit/numericalAnalysis/lowDiscrepancySequences/NiederreiterTestSupport.h"

namespace {

using Index = Niederreiter63::Index;
using Support = NiederreiterTestSupport<Niederreiter63>;

}

TEST(Niederreiter63Test, given_generator_when_getters_then_describeTheSequence) {
    // 1. Arrange and 2. Action
    const Niederreiter63 generator;

    // 3. Assert
    EXPECT_EQ(generator.getDimension(), 4u);
    EXPECT_EQ(generator.getNumberOfBits(), 63u);
    EXPECT_EQ(generator.getSkip(), static_cast<Index>(4096));
    EXPECT_EQ(sizeof(Niederreiter63::Point) / sizeof(Index), 4u);
}

// Components are NBITS-bit fractions: component / 2^NBITS and back
TEST(Niederreiter63Test, given_components_when_convertedToUnitIntervalAndBack_then_exact) {
    // 1. Arrange
    const Niederreiter63 generator;
    const Index one = 1;
    const Index top = (one << 63) - 1;

    // 2. Action and 3. Assert
    EXPECT_EQ(generator.toUnitInterval(0), 0.0);
    EXPECT_EQ(generator.toUnitInterval(one << (63 - 1)), 0.5);
    // A double has 53 significant bits, so components from
    // 2^63 - 512 up round to 2^63 and give the coordinate 1.0, not below it
    EXPECT_EQ(generator.toUnitInterval(top), 1.0);
    EXPECT_EQ(generator.toUnitInterval((one << 63) - 512), 1.0);
    EXPECT_LT(generator.toUnitInterval((one << 63) - 513), 1.0);
    EXPECT_EQ(generator.fromUnitInterval(0.5), one << (63 - 1));
    EXPECT_EQ(generator.fromUnitInterval(0.25), one << (63 - 2));
    // 63-bit components with at most 53 significant bits: exact doubles
    for ( Index n = 0; n < 100000; n++ ) {
        const Index component = ((n * 0x9E3779B97F4A7C15uLL) >> 11) << 10;
        ASSERT_EQ(generator.fromUnitInterval(generator.toUnitInterval(component)), component);
    }
}

TEST(Niederreiter63Test, given_anyIndex_when_radicalInverse_then_bitsMirrored) {
    // 1. Arrange
    const Niederreiter63 generator;

    for ( Index n = 0; n < 100000; n++ ) {
        // 2. Action
        const Index value = (n * 0x9E3779B97F4A7C15uLL) & (Support::rangeSize(generator) - 1);

        // 3. Assert
        ASSERT_EQ(generator.radicalInverse(value), Support::mirroredBits(value, generator.getNumberOfBits())) << "value " << value;
    }
    EXPECT_EQ(generator.radicalInverse(0), static_cast<Index>(0));
    EXPECT_EQ(generator.radicalInverse(1), Support::rangeSize(generator) >> 1);
    EXPECT_EQ(generator.radicalInverse(Support::rangeSize(generator) - 1), Support::rangeSize(generator) - 1);
}

// The generator matrix of the first component is the identity [BRAT1992]:
// component 0 is the radical inverse of the unskipped index
TEST(Niederreiter63Test, given_anyIndex_when_pointGenerated_then_firstComponentIsRadicalInverse) {
    // 1. Arrange
    const Niederreiter63 generator;
    Niederreiter63::Point point;

    for ( Index n = 0; n < 100000; n++ ) {
        // 2. Action
        generator.getPoint(n, point);

        // 3. Assert
        ASSERT_EQ(point[0], Support::mirroredBits(n + generator.getSkip(), generator.getNumberOfBits())) << "index " << n;
    }
}

TEST(Niederreiter63Test, given_everyComponent_when_alignedBlockOfPoints_then_oneInEachCell) {
    // 1. Arrange
    const Niederreiter63 generator;

    // 2. Action and 3. Assert
    Support::checkComponentStratification(generator);
}

TEST(Niederreiter63Test, given_dyadicBoxes_when_nextPointInRangeSearched_then_firstPointInBoxFound) {
    // 1. Arrange
    const Niederreiter63 generator;

    // 2. Action and 3. Assert
    Support::checkRangeSearch(generator);
}

// Fixed bug: the old static search corrupted its state on overflow and
// returned nullptr; now it fails without side effects
TEST(Niederreiter63Test, given_endOfIndexRange_when_nextPointInRangeSearched_then_failsWithoutChanges) {
    // 1. Arrange
    const Niederreiter63 generator;

    // 2. Action and 3. Assert
    Support::checkOverflow(generator);
}

TEST(Niederreiter63Test, given_pointsOfUnitSquare_when_folded_then_inStandardTriangle) {
    // 1. Arrange
    const Niederreiter63 generator;

    // 2. Action and 3. Assert
    Support::checkFolding(generator, 0x9E3779B97F4A7C15uLL, 0xC2B2AE3D27D4EB4FuLL);
}

TEST(Niederreiter63Test, given_anyIndex_when_samePointRequestedTwice_then_identical) {
    // 1. Arrange
    const Niederreiter63 generator;
    Niederreiter63::Point first;
    Niederreiter63::Point other;
    Niederreiter63::Point again;
    generator.getPoint(123456, first);

    // 2. Action
    generator.getPoint(7, other);
    generator.getPoint(123456, again);

    // 3. Assert
    for ( unsigned c = 0; c < generator.getDimension(); c++ ) {
        EXPECT_EQ(again[c], first[c]);
    }
}

/**
Hash of points, radical inverses and folded samples, from the static
implementation before the immutable redesign (RenderPark, 2026)
*/
TEST(Niederreiter63Test, given_pointsRadicalInversesAndFolds_when_hashed_then_matchPreRedesignOutput) {
    // 1. Arrange
    const Niederreiter63 generator;
    CharacterizationHash hash;
    Niederreiter63::Point point;

    // 2. Action
    for ( Index n = 0; n < 300000; n++ ) {
        generator.getPoint(n, point);
        for ( unsigned c = 0; c < generator.getDimension(); c++ ) {
            hash.addUnsignedLongLong(point[c]);
        }
    }
    for ( Index n = (1uLL << 40); n < (1uLL << 40) + 1000; n++ ) {
        generator.getPoint(n, point);
        for ( unsigned c = 0; c < generator.getDimension(); c++ ) {
            hash.addUnsignedLongLong(point[c]);
        }
    }
    for ( Index n = 0; n < 100000; n++ ) {
        hash.addUnsignedLongLong(generator.radicalInverse(n * 0x9E3779B97F4A7C15uLL));
    }
    for ( Index n = 0; n < 100000; n++ ) {
        Index a = (n * 0x9E3779B97F4A7C15uLL) >> 1;
        Index b = (n * 0xC2B2AE3D27D4EB4FuLL) >> 1;
        generator.foldSample(&a, &b);
        hash.addUnsignedLongLong(a);
        hash.addUnsignedLongLong(b);
    }

    // 3. Assert
    EXPECT_EQ(hash.getHash(), 0x88a7199922f103fcuLL);
}

/**
Hash of 40 consecutive range searches up and down, for the boxes of up to
8 bits, from the static implementation before the immutable redesign
*/
TEST(Niederreiter63Test, given_dyadicBoxes_when_rangeSearchesHashed_then_matchPreRedesignOutput) {
    // 1. Arrange
    const Niederreiter63 generator;
    CharacterizationHash hash;

    // 2. Action
    for ( int nmsb = 0; nmsb <= 8; nmsb++ ) {
        for ( Index cell = 0; cell < (static_cast<Index>(1) << (2 * nmsb)) && cell < 64; cell++ ) {
            const Index msb1 = cell & ((static_cast<Index>(1) << nmsb) - 1);
            const Index rmsb2 = nmsb ? ((cell >> nmsb) << (generator.getNumberOfBits() - nmsb)) : 0;
            for ( int direction = -1; direction <= 1; direction += 2 ) {
                Index index = direction > 0 ? 0 : (1uLL << 40);
                for ( int k = 0; k < 40; k++ ) {
                    Niederreiter63::Point point;
                    if ( !generator.getNextPointInRange(&index, direction, nmsb, msb1, rmsb2, point) ) {
                        hash.addUnsignedLongLong(0xDEAD);
                        break;
                    }
                    hash.addUnsignedLongLong(index);
                    for ( unsigned c = 0; c < generator.getDimension(); c++ ) {
                        hash.addUnsignedLongLong(point[c]);
                    }
                    index += direction;
                }
            }
        }
    }

    // 3. Assert
    EXPECT_EQ(hash.getHash(), 0xc19030cb7f811fe5uLL);
}

TEST(Niederreiter63Test, given_alignedBlocks_when_firstTwoComponents_then_zeroMNets) {
    // 1. Arrange
    const Niederreiter63 generator;

    // 2. Action and 3. Assert
    Support::checkFirstTwoComponentsAreZeroMNets(generator, static_cast<Index>(1) << 40);
}

TEST(Niederreiter63Test, given_consecutiveIndices_when_pointsGenerated_then_matchSequentialDefinition) {
    // 1. Arrange
    const Niederreiter63 generator;

    // 2. Action and 3. Assert
    Support::checkSequentialDefinition(generator, 0, 1 << 17);
    // The last 2^16 points of the index range
    Support::checkSequentialDefinition(generator, Support::rangeSize(generator) - generator.getSkip() - 65537, 1 << 16);
}

TEST(Niederreiter63Test, given_anyIndex_when_pointGenerated_then_secondComponentIsPascalMatrixProduct) {
    // 1. Arrange
    const Niederreiter63 generator;

    // 2. Action and 3. Assert
    Support::checkSecondComponentIsPascalMatrixProduct(generator, 0x9E3779B97F4A7C15uLL);
}

TEST(Niederreiter63Test, given_stratifiedPoints_when_folded_then_cellsMapToCellsTwoToOne) {
    // 1. Arrange
    const Niederreiter63 generator;

    // 2. Action and 3. Assert
    Support::checkFoldingKeepsStratification(generator, 0x9E3779B97F4A7C15uLL);
}

/**
The generator matrices of [BRAT1994] do not depend on the number of bits:
the first 31 digits (rows) of the first 31 columns of the 63-bit matrices
are the 31-bit matrices, so, for every unskipped index below 2^31, the top
31 bits of each 63-bit component are the 31-bit component
*/
TEST(Niederreiter63Test, given_indicesOf31BitRange_when_comparedWithNiederreiter31_then_top31BitsEqual) {
    // 1. Arrange
    const Niederreiter63 generator;
    const Niederreiter31 generator31;
    std::vector<Niederreiter31::Index> indices;
    for ( Niederreiter31::Index n = 0; n < 200000; n++ ) {
        indices.push_back(n);
        indices.push_back((n * 2654435761u) >> 2);
    }
    // The last indices of the 31-bit range
    for ( Niederreiter31::Index n = 2147483647u - 4096u - 1000u; n < 2147483647u - 4096u; n++ ) {
        indices.push_back(n);
    }

    for ( Niederreiter31::Index n : indices ) {
        // 2. Action
        Niederreiter63::Point point;
        Niederreiter31::Point point31;
        generator.getPoint(n, point);
        generator31.getPoint(n, point31);

        // 3. Assert
        for ( unsigned c = 0; c < generator.getDimension(); c++ ) {
            ASSERT_EQ(point[c] >> 32, static_cast<Index>(point31[c])) << "index " << n << " component " << c;
        }
    }
}
