#include <gtest/gtest.h>

#include "vsdk/toolkit/gui/gizmo/RayGizmo.h"

/*
C++ counterpart of Java's `RayGizmoRollIndicatorTest`.
*/
TEST(RayGizmoRollIndicatorTest, rollIndicator_isDisabledByDefault)
{
    // Action / Assert
    RayGizmo gizmo(nullptr, 0);
    EXPECT_FALSE(gizmo.isRollIndicatorEnabled());
}
