#include <gtest/gtest.h>
#include "vsdk/toolkit/common/linealAlgebra/Vector4Dd.h"

TEST(Vector4DdTest, DivideByW) {
    // Action
    const Vector4Dd dividedByW = Vector4Dd(4,6,8,2).dividedByW();

    // Assert
    EXPECT_TRUE(dividedByW.epsilonEquals(Vector4Dd(2,3,4,1), 1e-12));
}
