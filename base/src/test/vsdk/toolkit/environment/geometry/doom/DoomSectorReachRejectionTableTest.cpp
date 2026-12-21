#include <gtest/gtest.h>

#include "vsdk/toolkit/environment/geometry/doom/DoomSectorReachRejectionTable.h"

TEST(DoomSectorReachRejectionTableTest, BitOfEachPair)
{
    // Arrange: 3 sectors, 9 bits; pairs (0, 1) and (2, 2) rejected
    java::ArrayList<unsigned char> bytes;
    bytes.add(0x02);
    bytes.add(0x01);
    const DoomSectorReachRejectionTable reject(3, bytes);

    // Assert
    EXPECT_EQ(reject.getNeededBytes(), 2);
    EXPECT_TRUE(reject.isRejected(0, 1));
    EXPECT_FALSE(reject.isRejected(1, 0));
    EXPECT_TRUE(reject.isRejected(2, 2));
    EXPECT_FALSE(reject.isRejected(2, 1));
}

TEST(DoomSectorReachRejectionTableTest, ShortLumpDoesNotCoverEveryPair)
{
    // Arrange: 3 sectors need 2 bytes; the lump has 1
    java::ArrayList<unsigned char> bytes;
    bytes.add(0xff);
    const DoomSectorReachRejectionTable reject(3, bytes);

    // Assert
    EXPECT_TRUE(reject.covers(2, 1));
    EXPECT_FALSE(reject.covers(2, 2));
}
