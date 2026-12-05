#include <gtest/gtest.h>

#include "java/lang/String.h"
#include "vsdk/toolkit/common/linealAlgebra/Quaterniond.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/gui/tangibleInterfaces/TangibleInterfaceEvent.h"

/**
C++ port of `java/base/src/test/vsdk/toolkit/gui/tangibleInterfaces/TangibleInterfaceEventTest.java`.
The event keeps copies of the pose.
*/
TEST(TangibleInterfaceEventTest, given_pose_when_buildingAnEvent_then_keepsItsMarkerGroupAndPose)
{
    // 1. Arrange
    Vector3Dd position(1, 2, 3);
    Quaterniond rotation(Vector3Dd(0, 1, 0), 1);

    // Action
    TangibleInterfaceEvent event("rayCube", position, rotation);

    // Assert
    EXPECT_STREQ(event.getId().c_str(), "rayCube");
    EXPECT_TRUE(event.getPosition() == position);
    EXPECT_TRUE(event.getRotation().direction() == rotation.direction());
    EXPECT_DOUBLE_EQ(event.getRotation().magnitude(), 1.0);
    EXPECT_STREQ(event.toString().c_str(),
                 "TangibleInterfaceEvent{id=rayCube, position=<1.00, 2.00, 3.00>, "
                 "rotation=<0.00, 1.00, 0.00> / 1.00}");
}
