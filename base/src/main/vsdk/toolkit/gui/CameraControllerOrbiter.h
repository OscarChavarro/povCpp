#ifndef __CAMERA_CONTROLLER_ORBITER__
#define __CAMERA_CONTROLLER_ORBITER__

#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/gui/CameraController.h"
class Camera;

/**
Orbits the camera around a point of interest.

Keys: the arrows orbit it (by an angle that depends on the field of view),
S and s roll it 5 degrees, x/X, y/Y and z/Z move it by the delta movement
along the axes (and the point of interest to its focused position), the
view volume keys of `CameraController` (A/a, N/n, F/f and p) change its
view volume, and i prints it.

Mouse: dragging with button 1 orbits it, with button 2 moves it sideways
and up or down (and the point of interest to its focused position), and
with button 3 advances and rolls it; the wheel widens or narrows its view
volume.

C++ port note: Java takes a null point of interest as the origin; here the
point is a value.
*/
class CameraControllerOrbiter : public CameraController {
public:
    explicit CameraControllerOrbiter(Camera* camera);
    virtual ~CameraControllerOrbiter() {}

    double getDeltaMovement() const;
    void setDeltaMovement(double val) override;

    Vector3Dd getPointOfInterest() const;
    void setPointOfInterest(const Vector3Dd& pointOfInterest);

    bool processKeyPressedEvent(const KeyEvent& keyEvent) override;
    bool processKeyReleasedEvent(const KeyEvent& keyEvent) override;
    bool processMousePressedEvent(const MouseEvent& e) override;
    bool processMouseReleasedEvent(const MouseEvent& e) override;
    bool processMouseClickedEvent(const MouseEvent& e) override;
    bool processMouseMovedEvent(const MouseEvent& e) override;
    bool processMouseDraggedEvent(const MouseEvent& e) override;
    bool processMouseWheelEvent(const MouseEvent& e) override;

    Camera* getCamera() override;
    void setCamera(Camera* camera) override;

private:
    Camera* camera;
    int oldMouseX;
    int oldMouseY;
    double deltaMovement;
    Vector3Dd pointOfInterest;

    bool orbitAroundPointOfInterest(double yawDelta, double pitchDelta);
    void translateWithPointOfInterest(double dx, double dy, double dz);
};

#endif
