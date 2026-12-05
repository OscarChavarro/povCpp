#include <gtest/gtest.h>
#include "vsdk/toolkit/common/linealAlgebra/Vector4Df.h"

TEST(Vector4DfTest, DivideByW) {
    // Action
    const Vector4Df dividedByW = Vector4Df(4,6,8,2).dividedByW();

    // Assert
    EXPECT_TRUE(dividedByW.epsilonEquals(Vector4Df(2,3,4,1), 1e-5f));
}
