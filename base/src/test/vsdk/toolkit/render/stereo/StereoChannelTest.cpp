#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/stereo/StereoChannel.h"

TEST(StereoChannelTest, given_channels_when_swappedOrNot_then_eyeFollows)
{
    // 1. Arrange
    bool swapped = true;

    // Action
    bool leftOfLeft = StereoChannel::isLeftEye(true, !swapped);
    bool leftOfSwappedLeft = StereoChannel::isLeftEye(true, swapped);
    bool leftOfSwappedRight = StereoChannel::isLeftEye(false, swapped);

    // Assert
    EXPECT_TRUE(leftOfLeft);
    EXPECT_FALSE(leftOfSwappedLeft);
    EXPECT_TRUE(leftOfSwappedRight);
}

TEST(StereoChannelTest, given_viewport_when_sideBySideComputed_then_halvesForEachEye)
{
    // 1. Arrange
    int viewport[4] = { 10, 20, 301, 200 };
    int left[4];
    int right[4];

    // Action
    StereoChannel::calculateSideBySideViewport(viewport, true, left);
    StereoChannel::calculateSideBySideViewport(viewport, false, right);

    // Assert
    int expectedLeft[4] = { 10, 20, 150, 200 };
    int expectedRight[4] = { 160, 20, 150, 200 };
    for ( int i = 0; i < 4; i++ ) {
        EXPECT_EQ(left[i], expectedLeft[i]) << i;
        EXPECT_EQ(right[i], expectedRight[i]) << i;
    }
}

TEST(StereoChannelTest, given_oddHeight_when_interlaceRowsComputed_then_everyOtherRowFromZero)
{
    // 1. Arrange
    int height = 5;

    // Action
    java::ArrayList<int> rows = StereoChannel::calculateInterlaceMarkedRows(
        height);

    // Assert
    ASSERT_EQ(rows.size(), 3);
    EXPECT_EQ(rows.get(0), 0);
    EXPECT_EQ(rows.get(1), 2);
    EXPECT_EQ(rows.get(2), 4);
    EXPECT_EQ(StereoChannel::calculateInterlaceMarkedRows(0).size(), 0);
    EXPECT_TRUE(StereoChannel::isDrawnOnMarkedRows(false));
    EXPECT_FALSE(StereoChannel::isDrawnOnMarkedRows(true));
}
