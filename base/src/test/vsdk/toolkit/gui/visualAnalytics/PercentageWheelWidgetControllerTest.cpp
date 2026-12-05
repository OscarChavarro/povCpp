#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/gui/MouseEvent.h"
#include "vsdk/toolkit/gui/visualAnalytics/PercentageWheelWidgetController.h"

/**
C++ port of
`java/base/src/test/vsdk/toolkit/gui/visualAnalytics/PercentageWheelWidgetControllerTest.java`.
The selection of the sectors of a percentage wheel with the mouse. The
camera is at (0, -10, 10) looking at the origin, so the central pixel of its
320x320 viewport (160, 159) sees the origin; the wheel is moved so that the
origin is at 45, 135, 225 or 315 degrees around its position.
*/

namespace {

Camera camera()
{
    Camera camera;
    camera.setPosition(Vector3Dd(0, -10, 10));
    camera.setFocusedPositionMaintainingOrthogonality(Vector3Dd(0, 0, 0));
    camera.updateVectors();
    return camera;
}

MouseEvent centralPixel()
{
    MouseEvent event;
    event.setX(160);
    event.setY(159);
    return event;
}

void addSectors(VisualVariableSet& dataset, int sectors)
{
    int i;
    for ( i = 0; i < sectors; i++ ) {
        dataset.getDoubles().add(new VisualDoubleVariable());
    }
}

}

TEST(PercentageWheelWidgetControllerTest, given_fourSectors_when_pressingOverEachOne_then_selectsItCounterclockwiseFromX)
{
    // 1. Arrange
    VisualVariableSet dataset;
    addSectors(dataset, 4);
    PercentageWheelWidget wheel(&dataset);
    PercentageWheelWidgetController controller(&wheel);
    Vector3Dd positions[] = {
        Vector3Dd(-0.3, -0.3, 0), Vector3Dd(0.3, -0.3, 0),
        Vector3Dd(0.3, 0.3, 0), Vector3Dd(-0.3, 0.3, 0)
    };
    int i;

    for ( i = 0; i < 4; i++ ) {
        // 1. Arrange
        wheel.setPosition(positions[i]);
        Camera c = camera();

        // Action
        bool pressed = controller.processMousePressedEvent(centralPixel(), c);

        // Assert
        EXPECT_TRUE(pressed);
        EXPECT_EQ(wheel.getSelectedSector(), i);
    }
    EXPECT_EQ(wheel.getHighligtedSector(), -1);
    EXPECT_EQ(controller.getControlledWidget(), &wheel);
}

TEST(PercentageWheelWidgetControllerTest, given_wheel_when_movingOverASector_then_highlightsIt)
{
    // 1. Arrange
    VisualVariableSet dataset;
    addSectors(dataset, 4);
    PercentageWheelWidget wheel(&dataset);
    PercentageWheelWidgetController controller(&wheel);
    wheel.setPosition(Vector3Dd(0.3, -0.3, 0));
    Camera c = camera();

    // Action
    bool moved = controller.processMouseMovedEvent(centralPixel(), c);

    // Assert
    EXPECT_TRUE(moved);
    EXPECT_EQ(wheel.getHighligtedSector(), 1);
    EXPECT_EQ(wheel.getSelectedSector(), -1);
}

TEST(PercentageWheelWidgetControllerTest, given_pointOutsideTheRing_when_pressing_then_nothingIsSelected)
{
    // 1. Arrange
    VisualVariableSet dataset;
    addSectors(dataset, 4);
    PercentageWheelWidget wheel(&dataset);
    PercentageWheelWidgetController controller(&wheel);
    Camera c = camera();

    // Action
    // The origin at the center of the wheel, inside its label
    bool atTheCenter = controller.processMousePressedEvent(centralPixel(), c);
    // The origin at 0.42 units, beyond the border of a wheel scaled to 0.4
    wheel.setPosition(Vector3Dd(-0.3, -0.3, 0));
    wheel.setScale(0.4);
    bool beyondTheBorder = controller.processMouseMovedEvent(centralPixel(), c);

    // Assert
    EXPECT_FALSE(atTheCenter);
    EXPECT_FALSE(beyondTheBorder);
    EXPECT_EQ(wheel.getSelectedSector(), -1);
    EXPECT_EQ(wheel.getHighligtedSector(), -1);
}

TEST(PercentageWheelWidgetControllerTest, given_wheelWithoutSectors_when_pressing_then_nothingIsSelected)
{
    // 1. Arrange
    VisualVariableSet dataset;
    PercentageWheelWidget wheel(&dataset);
    PercentageWheelWidgetController controller(&wheel);
    wheel.setPosition(Vector3Dd(-0.3, -0.3, 0));
    Camera c = camera();

    // Action
    bool pressed = controller.processMousePressedEvent(centralPixel(), c);

    // Assert
    EXPECT_FALSE(pressed);
    EXPECT_EQ(wheel.getSelectedSector(), -1);
}

TEST(PercentageWheelWidgetControllerTest, given_cameraLookingAwayFromThePlane_when_pressing_then_nothingIsSelected)
{
    // 1. Arrange
    VisualVariableSet dataset;
    addSectors(dataset, 4);
    PercentageWheelWidget wheel(&dataset);
    PercentageWheelWidgetController controller(&wheel);
    Camera c;
    c.setPosition(Vector3Dd(0, -10, 10));
    c.setFocusedPositionMaintainingOrthogonality(Vector3Dd(0, 0, 20));
    c.updateVectors();

    // Action
    bool pressed = controller.processMousePressedEvent(centralPixel(), c);

    // Assert
    EXPECT_FALSE(pressed);
}

TEST(PercentageWheelWidgetControllerTest, given_wheel_when_releasingOrClicking_then_nothingHappens)
{
    // 1. Arrange
    VisualVariableSet dataset;
    addSectors(dataset, 4);
    PercentageWheelWidget wheel(&dataset);
    PercentageWheelWidgetController controller(&wheel);

    // Action
    bool released = controller.processMouseReleasedEvent(centralPixel());
    bool clicked = controller.processMouseClickedEvent(centralPixel());

    // Assert
    EXPECT_FALSE(released);
    EXPECT_FALSE(clicked);
}
