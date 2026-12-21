#include <gtest/gtest.h>
#include "vsdk/toolkit/numericalAnalysis/pseudoRandomNumberGeneration/Rand48.h"

/**
The expected values were taken from the GNU C library (drand48, erand48,
lrand48, srand48 and seed48 of glibc 2.39 on x86_64). A 48-bit state
{w0, w1, w2} is the integer w0 + w1 2^16 + w2 2^32, and drand48 gives it
divided by 2^48. Every test sets the shared state first, since the tests
share it.
*/

namespace {

const double TWO_TO_16 = 65536.0;
const double TWO_TO_48 = 281474976710656.0;

double
stateValue(const unsigned short words[3]) {
    return ((words[2] * TWO_TO_16 + words[1]) * TWO_TO_16 + words[0]) / TWO_TO_48;
}

/** The shared state, read through seed48 and set back */
void
readSharedState(unsigned short words[3]) {
    const unsigned short zero[3] = {0, 0, 0};
    const unsigned short *previous = Rand48::seed48(zero);
    for ( int i = 0; i < 3; i++ ) {
        words[i] = previous[i];
    }
    Rand48::seed48(words);
}

}

TEST(Rand48Test, given_seed_when_drand48_then_matchesTheCLibrary) {
    // 1. Arrange
    const unsigned short expected[6][3] = {
        {0x5101, 0x0D54, 0xDFA3},
        {0x6378, 0xF899, 0xB364},
        {0x2A23, 0x6B4D, 0x3C59},
        {0x62F2, 0x35FA, 0xB0D6},
        {0x8D15, 0x0399, 0x930F},
        {0xEFFC, 0xC27D, 0x55EF}
    };
    Rand48::srand48(20261208L);

    for ( int i = 0; i < 6; i++ ) {
        // 2. Action
        const double value = Rand48::drand48();

        // 3. Assert
        EXPECT_EQ(value, stateValue(expected[i]));
        EXPECT_GE(value, 0.0);
        EXPECT_LT(value, 1.0);
    }
}

TEST(Rand48Test, given_zeroState_when_drand48_then_addendOverTwoTo48) {
    // 1. Arrange: the state of glibc before any seeding
    const unsigned short zero[3] = {0, 0, 0};
    Rand48::seed48(zero);

    // 2. Action
    const double value = Rand48::drand48();

    // 3. Assert
    EXPECT_EQ(value, 11.0 / TWO_TO_48);
}

TEST(Rand48Test, given_negativeSeed_when_srand48_then_low32BitsThen330E) {
    // 1. Arrange
    unsigned short words[3];

    // 2. Action
    Rand48::srand48(-1L);
    readSharedState(words);

    // 3. Assert
    EXPECT_EQ(words[0], 0x330E);
    EXPECT_EQ(words[1], 0xFFFF);
    EXPECT_EQ(words[2], 0xFFFF);
}

TEST(Rand48Test, given_seed_when_lrand48_then_matchesTheCLibrary) {
    // 1. Arrange
    const long expected[4] = {89400484L, 976015093L, 1792756325L, 721524505L};
    Rand48::srand48(1L);

    for ( int i = 0; i < 4; i++ ) {
        // 2. Action and 3. Assert
        EXPECT_EQ(Rand48::lrand48(), expected[i]);
    }
}

TEST(Rand48Test, given_callerState_when_erand48_then_matchesTheCLibraryAndLeavesSharedState) {
    // 1. Arrange
    const unsigned short expected[4][3] = {
        {0x782F, 0x916A, 0x495E},
        {0x660E, 0x1FA3, 0xEF34},
        {0x0801, 0x7F2B, 0x8906},
        {0x4E78, 0x0D6F, 0xE2A6}
    };
    unsigned short xsubi[3] = {0x1234, 0x5678, 0x9ABC};
    const unsigned short shared[3] = {0x0001, 0x0002, 0x0003};
    unsigned short sharedAfter[3];
    Rand48::seed48(shared);

    for ( int i = 0; i < 4; i++ ) {
        // 2. Action
        const double value = Rand48::erand48(xsubi);

        // 3. Assert
        EXPECT_EQ(xsubi[0], expected[i][0]);
        EXPECT_EQ(xsubi[1], expected[i][1]);
        EXPECT_EQ(xsubi[2], expected[i][2]);
        EXPECT_EQ(value, stateValue(expected[i]));
    }
    readSharedState(sharedAfter);
    EXPECT_EQ(sharedAfter[0], shared[0]);
    EXPECT_EQ(sharedAfter[1], shared[1]);
    EXPECT_EQ(sharedAfter[2], shared[2]);
}

TEST(Rand48Test, given_state_when_seed48_then_givesBackThePreviousState) {
    // 1. Arrange
    const unsigned short first[3] = {0x0001, 0x0002, 0x0003};
    const unsigned short second[3] = {0xAAAA, 0xBBBB, 0xCCCC};
    Rand48::seed48(first);

    // 2. Action
    const unsigned short *previous = Rand48::seed48(second);

    // 3. Assert
    EXPECT_EQ(previous[0], 0x0001);
    EXPECT_EQ(previous[1], 0x0002);
    EXPECT_EQ(previous[2], 0x0003);
}

TEST(Rand48Test, given_sameState_when_drand48AndErand48_then_sameSequence) {
    // 1. Arrange
    const unsigned short start[3] = {0xAAAA, 0xBBBB, 0xCCCC};
    unsigned short own[3] = {0xAAAA, 0xBBBB, 0xCCCC};
    Rand48::seed48(start);

    for ( int i = 0; i < 100; i++ ) {
        // 2. Action and 3. Assert
        EXPECT_EQ(Rand48::drand48(), Rand48::erand48(own));
    }
}

TEST(Rand48Test, given_sameState_when_lrand48_then_31HighBitsOfDrand48State) {
    // 1. Arrange
    const unsigned short start[3] = {0x1357, 0x2468, 0x9BDF};
    unsigned short own[3] = {0x1357, 0x2468, 0x9BDF};
    Rand48::seed48(start);

    for ( int i = 0; i < 100; i++ ) {
        // 2. Action
        const long value = Rand48::lrand48();
        Rand48::erand48(own);

        // 3. Assert
        EXPECT_EQ(value, static_cast<long>(own[2]) * 32768L + static_cast<long>(own[1] >> 1));
    }
}

TEST(Rand48Test, given_seed_when_100000Drand48_then_stateMatchesTheCLibrary) {
    // 1. Arrange
    unsigned short words[3];
    Rand48::srand48(7L);

    // 2. Action
    for ( int i = 0; i < 100000; i++ ) {
        Rand48::drand48();
    }
    readSharedState(words);

    // 3. Assert
    EXPECT_EQ(words[0], 0x2FAE);
    EXPECT_EQ(words[1], 0x23C2);
    EXPECT_EQ(words[2], 0x1C91);
}
