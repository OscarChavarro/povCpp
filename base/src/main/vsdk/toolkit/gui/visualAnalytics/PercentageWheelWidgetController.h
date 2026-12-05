#ifndef __PERCENTAGE_WHEEL_WIDGET_CONTROLLER__
#define __PERCENTAGE_WHEEL_WIDGET_CONTROLLER__

#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/gui/Controller.h"
#include "vsdk/toolkit/gui/MouseEvent.h"
#include "vsdk/toolkit/gui/visualAnalytics/PercentageWheelWidget.h"

/**
Selects and highlights the sectors of a `PercentageWheelWidget` with the
mouse: the ray of the pixel hits the plane z = position of the widget, and
the angle of the hit point around the position gives the sector, counted
counterclockwise from the x axis, when its distance to the position (in
units of the scale) is between the inner radius and the outer border.

C++ port note: the controller does not own its widget.
*/
class PercentageWheelWidgetController : public Controller {
private:
    PercentageWheelWidget* controlledWidget;

    /**
    @return the sector under the pixel, or -1 if the pixel is not over the
    wheel or the wheel has no sectors
    */
    int selectSector(int x, int y, Camera& c) const;

public:
    explicit PercentageWheelWidgetController(PercentageWheelWidget* controlledWidget);
    virtual ~PercentageWheelWidgetController() {}

    bool processMousePressedEvent(const MouseEvent& e, Camera& c);
    bool processMouseReleasedEvent(const MouseEvent& e);
    bool processMouseClickedEvent(const MouseEvent& e);
    bool processMouseMovedEvent(const MouseEvent& e, Camera& c);

    /**
    @return the controlledWidget
    */
    PercentageWheelWidget* getControlledWidget() const;
};

#endif
