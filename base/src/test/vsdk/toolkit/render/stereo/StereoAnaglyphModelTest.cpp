#include <gtest/gtest.h>

#include "vsdk/toolkit/render/stereo/StereoAnaglyphModel.h"

TEST(StereoAnaglyphModelTest, given_defaultModel_when_queried_then_redLeftBlueRightBlended)
{
    // 1. Arrange
    StereoAnaglyphModel model;

    // Action
    ColorRgb leftBlend = model.calculateBlendColor(true);

    // Assert
    EXPECT_TRUE(model.isColorBlendMethod());
    EXPECT_EQ(model.getEyeColor(true).distance(
        StereoAnaglyphModel::DEFAULT_LEFT_COLOR), 0.0);
    EXPECT_EQ(model.getEyeColor(false).distance(
        StereoAnaglyphModel::DEFAULT_RIGHT_COLOR), 0.0);
    EXPECT_NEAR(leftBlend.r(), 0, 1e-12);
    EXPECT_NEAR(leftBlend.g(), 1, 1e-12);
    EXPECT_NEAR(leftBlend.b(), 1, 1e-12);
}

TEST(StereoAnaglyphModelTest, given_maskMethod_when_masksComputed_then_channelsAboveOneHalf)
{
    // 1. Arrange
    StereoAnaglyphModel model;
    model.setBlendingMethod(false, ColorRgb(0.9, 0.5, 0.1),
        ColorRgb(0.2, 0.6, 0.7));
    bool left[3];
    bool right[3];

    // Action
    model.calculateColorMask(true, left);
    model.calculateColorMask(false, right);

    // Assert
    EXPECT_FALSE(model.isColorBlendMethod());
    EXPECT_TRUE(left[0]);
    EXPECT_FALSE(left[1]);
    EXPECT_FALSE(left[2]);
    EXPECT_FALSE(right[0]);
    EXPECT_TRUE(right[1]);
    EXPECT_TRUE(right[2]);
}
