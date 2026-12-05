#include <gtest/gtest.h>

#include "vsdk/toolkit/render/stereo/AutoStereogramParameters.h"

TEST(AutoStereogramParametersTest, given_defaultParameters_when_read_then_commonSirdValues)
{
    // 1. Arrange
    AutoStereogramParameters p;

    // Action
    double observation = p.getObservationDistance();

    // Assert
    EXPECT_EQ(observation, 14.0);
    EXPECT_EQ(p.getEyeSeparationDistance(), 2.3228);
    EXPECT_EQ(p.getMaxDistance(), 12);
    EXPECT_EQ(p.getMinDistance(), 6);
    EXPECT_EQ(p.getHorizontalPPI(), 112);
    EXPECT_EQ(p.getVerticalPPI(), 112);
}

TEST(AutoStereogramParametersTest, given_parameters_when_changed_then_newValuesKept)
{
    // 1. Arrange
    AutoStereogramParameters p(10, 2, 8, 4, 96, 72);

    // Action
    p.setMinDistance(5);
    p.setVerticalPPI(80);

    // Assert
    EXPECT_EQ(p.getObservationDistance(), 10);
    EXPECT_EQ(p.getMinDistance(), 5);
    EXPECT_EQ(p.getVerticalPPI(), 80);
    EXPECT_EQ(p.getHorizontalPPI(), 96);
}
