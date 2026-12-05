#include <cmath>
#include <gtest/gtest.h>
#include "java/lang/Double.h"
#include "java/util/ArrayList.txx"

TEST(DoubleTest, DistinguishesSignedZeroAndOrdersNaNLast) {
    // Action
    const int comparison1 = java::Double::compare(-0.0, 0.0);
    const int comparison2 = java::Double::compare(0.0, -0.0);
    const int comparison3 = java::Double::compare(1.5, 1.5);
    const int comparison4 = java::Double::compare(NAN, NAN);
    const int comparison5 = java::Double::compare(NAN, 1e308);
    const int comparison6 = java::Double::compare(-1.0, 2.0);

    // Assert
    EXPECT_LT(comparison1, 0);
    EXPECT_GT(comparison2, 0);
    EXPECT_EQ(0, comparison3);
    EXPECT_EQ(0, comparison4);
    EXPECT_GT(comparison5, 0);
    EXPECT_LT(comparison6, 0);
}
