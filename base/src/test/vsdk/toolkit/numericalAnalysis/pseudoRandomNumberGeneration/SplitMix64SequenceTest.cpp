#include <gtest/gtest.h>
#include "vsdk/toolkit/numericalAnalysis/pseudoRandomNumberGeneration/SplitMix64Sequence.h"

/**
The expected values were computed with the 64-bit reference code of the
SplitMix64 output function [STEE2014] (Stafford's Mix13 [STAF2011]): value k
of sequence s is mix(s * 2^32 + k) >> 11, given here as its 21 high and 32
low bits, divided by 2^53.
*/

namespace {

double
unitValue(unsigned long high21, unsigned long low32) {
    return (static_cast<double>(high21) * 4294967296.0 + static_cast<double>(low32)) / 9007199254740992.0;
}

}

TEST(SplitMix64SequenceTest, given_sequences_when_firstValues_then_matchReferenceMixer) {
    // 1. Arrange
    const unsigned sequences[3] = {0x00000000u, 0x00000001u, 0xDEADBEEFu};
    const unsigned long expected[3][3][2] = {
        {{0x000000uL, 0x00000000uL}, {0x0AD242uL, 0xC3A20160uL}, {0x1B7A47uL, 0x12E74562uL}},
        {{0x1B0416uL, 0xFD22161FuL}, {0x020DC2uL, 0x364447EDuL}, {0x1E58D2uL, 0x49CFBFDAuL}},
        {{0x1B6DBFuL, 0x72FCDBDDuL}, {0x0BB19FuL, 0x429498FDuL}, {0x139F23uL, 0x333038B4uL}}
    };

    for ( int s = 0; s < 3; s++ ) {
        SplitMix64Sequence sequence;
        sequence.startSequence(sequences[s]);
        for ( int k = 0; k < 3; k++ ) {
            // 2. Action
            const double value = sequence.nextUnitInterval();

            // 3. Assert
            EXPECT_EQ(value, unitValue(expected[s][k][0], expected[s][k][1]));
        }
    }
}

TEST(SplitMix64SequenceTest, given_newSequence_when_firstValue_then_sequenceZero) {
    // 1. Arrange
    SplitMix64Sequence fresh;
    SplitMix64Sequence started;
    started.startSequence(0u);

    for ( int k = 0; k < 10; k++ ) {
        // 2. Action and 3. Assert
        EXPECT_EQ(fresh.nextUnitInterval(), started.nextUnitInterval());
    }
}

TEST(SplitMix64SequenceTest, given_sequence_when_100000Values_then_lastMatchesReferenceMixer) {
    // 1. Arrange
    SplitMix64Sequence sequence;
    double value = -1.0;
    double minimum = 1.0;
    double maximum = 0.0;
    sequence.startSequence(12345u);

    // 2. Action
    for ( int k = 0; k < 100000; k++ ) {
        value = sequence.nextUnitInterval();
        if ( value < minimum ) {
            minimum = value;
        }
        if ( value > maximum ) {
            maximum = value;
        }
    }

    // 3. Assert
    EXPECT_EQ(value, unitValue(0x0A8048uL, 0x3EF1E24CuL));
    EXPECT_GE(minimum, 0.0);
    EXPECT_LT(maximum, 1.0);
}

TEST(SplitMix64SequenceTest, given_restartedSequence_when_values_then_repeated) {
    // 1. Arrange
    SplitMix64Sequence sequence;
    double first[5];
    int k;
    sequence.startSequence(77u);
    for ( k = 0; k < 5; k++ ) {
        first[k] = sequence.nextUnitInterval();
    }

    // 2. Action
    sequence.startSequence(77u);

    // 3. Assert
    for ( k = 0; k < 5; k++ ) {
        EXPECT_EQ(sequence.nextUnitInterval(), first[k]);
    }
}
