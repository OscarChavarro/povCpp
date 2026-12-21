#include <gtest/gtest.h>
#include <cmath>
#include "vsdk/toolkit/numericalAnalysis/monteCarlo/StratifiedSampling2D.h"
#include "vsdk/toolkit/numericalAnalysis/pseudoRandomNumberGeneration/Rand48.h"
#include "vsdk/toolkit/numericalAnalysis/pseudoRandomNumberGeneration/SplitMix64Sequence.h"

/**
The samples are checked against a replay of the uniform numbers they draw: a
second sequence started like the one given, or erand48 on a copy of the shared
Rand48 state.
*/

namespace {

/**
Draws numberOfSamples samples of a grid of columns x rows from sequence s,
and checks each against the cell it must fall in and the replay of its two
uniform numbers
*/
void
checkGrid(int numberOfSamples, int columns, int rows, unsigned s) {
    StratifiedSampling2D sampler(numberOfSamples);
    SplitMix64Sequence sequence;
    SplitMix64Sequence replay;
    sequence.startSequence(s);
    replay.startSequence(s);

    for ( int k = 0; k < numberOfSamples; k++ ) {
        double x1 = -1.0;
        double x2 = -1.0;
        const int column = k % columns;
        const int row = k / columns;

        sampler.sample(&x1, &x2, &sequence);

        const double u1 = replay.nextUnitInterval();
        const double u2 = replay.nextUnitInterval();
        EXPECT_EQ(x1, (column + u1) / static_cast<double>(columns));
        EXPECT_EQ(x2, (row + u2) / static_cast<double>(rows));
        EXPECT_EQ(static_cast<int>(std::floor(x1 * columns)), column);
        EXPECT_EQ(static_cast<int>(std::floor(x2 * rows)), row);
    }
}

}

TEST(StratifiedSampling2DTest, given_squareCount_when_sampled_then_oneSamplePerCellRowByRow) {
    // 1. Arrange, 2. Action and 3. Assert
    checkGrid(16, 4, 4, 3u);
    checkGrid(1, 1, 1, 4u);
}

TEST(StratifiedSampling2DTest, given_compositeCount_when_sampled_then_largestDivisorUpToRootColumns) {
    // 1. Arrange, 2. Action and 3. Assert: 12 = 4 x 3, 8 = 2 x 4, 6 = 3 x 2
    checkGrid(12, 4, 3, 5u);
    checkGrid(8, 2, 4, 6u);
    checkGrid(6, 3, 2, 7u);
}

TEST(StratifiedSampling2DTest, given_primeCount_when_sampled_then_oneColumnOfRows) {
    // 1. Arrange, 2. Action and 3. Assert
    checkGrid(7, 1, 7, 8u);
    checkGrid(13, 1, 13, 9u);
}

TEST(StratifiedSampling2DTest, given_cellsUsed_when_sampledAgain_then_uniformOverSquare) {
    // 1. Arrange
    StratifiedSampling2D sampler(4);
    SplitMix64Sequence sequence;
    SplitMix64Sequence replay;
    double x1;
    double x2;
    int k;
    sequence.startSequence(10u);
    replay.startSequence(10u);
    for ( k = 0; k < 4; k++ ) {
        sampler.sample(&x1, &x2, &sequence);
        replay.nextUnitInterval();
        replay.nextUnitInterval();
    }

    for ( k = 0; k < 5; k++ ) {
        // 2. Action
        sampler.sample(&x1, &x2, &sequence);

        // 3. Assert
        EXPECT_EQ(x1, replay.nextUnitInterval());
        EXPECT_EQ(x2, replay.nextUnitInterval());
    }
}

TEST(StratifiedSampling2DTest, given_nonPositiveCount_when_sampled_then_uniformOverSquare) {
    const int counts[2] = {0, -3};
    for ( int c = 0; c < 2; c++ ) {
        // 1. Arrange
        StratifiedSampling2D sampler(counts[c]);
        SplitMix64Sequence sequence;
        SplitMix64Sequence replay;
        double x1;
        double x2;
        sequence.startSequence(11u);
        replay.startSequence(11u);

        for ( int k = 0; k < 3; k++ ) {
            // 2. Action
            sampler.sample(&x1, &x2, &sequence);

            // 3. Assert
            EXPECT_EQ(x1, replay.nextUnitInterval());
            EXPECT_EQ(x2, replay.nextUnitInterval());
        }
    }
}

TEST(StratifiedSampling2DTest, given_noSequence_when_sampled_then_drawsFromSharedRand48State) {
    // 1. Arrange
    const unsigned short start[3] = {0x1111, 0x2222, 0x3333};
    unsigned short replay[3] = {0x1111, 0x2222, 0x3333};
    StratifiedSampling2D sampler(9);
    double x1;
    double x2;
    Rand48::seed48(start);

    for ( int k = 0; k < 12; k++ ) {
        // 2. Action
        sampler.sample(&x1, &x2);

        // 3. Assert: 3 x 3 cells, then uniform
        const double u1 = Rand48::erand48(replay);
        const double u2 = Rand48::erand48(replay);
        if ( k < 9 ) {
            EXPECT_EQ(x1, (k % 3 + u1) / 3.0);
            EXPECT_EQ(x2, (k / 3 + u2) / 3.0);
        } else {
            EXPECT_EQ(x1, u1);
            EXPECT_EQ(x2, u2);
        }
    }
    EXPECT_EQ(Rand48::drand48(), Rand48::erand48(replay));
}
