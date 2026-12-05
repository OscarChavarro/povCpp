#ifndef __CAMERA_CONTROLLER__
#define __CAMERA_CONTROLLER__

#include "vsdk/toolkit/common/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/gui/Controller.h"
#include "vsdk/toolkit/gui/KeyEvent.h"
#include "vsdk/toolkit/gui/MouseEvent.h"
class Camera;

/**
A `CameraController` changes a `Camera` from the keyboard and the mouse.
Besides the interface of the controllers, this class gives them the
operations they share: the steps of the view volume (field of view,
orthogonal zoom, near and far planes) and the moves of the camera.

The rotation matrix of a camera has its front, left and up axes as
columns 0, 1 and 2.
*/
class CameraController : public Controller {
public:
    virtual ~CameraController() {}

    virtual bool processKeyPressedEvent(const KeyEvent& keyEvent) = 0;
    virtual bool processKeyReleasedEvent(const KeyEvent& keyEvent) = 0;
    virtual bool processMousePressedEvent(const MouseEvent& e) = 0;
    virtual bool processMouseReleasedEvent(const MouseEvent& e) = 0;
    virtual bool processMouseClickedEvent(const MouseEvent& e) = 0;
    virtual bool processMouseMovedEvent(const MouseEvent& e) = 0;
    virtual bool processMouseDraggedEvent(const MouseEvent& e) = 0;
    virtual bool processMouseWheelEvent(const MouseEvent& e) = 0;

    virtual Camera* getCamera() = 0;
    virtual void setCamera(Camera* camera) = 0;
    virtual void setDeltaMovement(double factor) = 0;

    virtual void tick(double inCurrentTime) {}

protected:
    /** Tolerance of the comparisons with the limits of the view volume */
    static const double EPSILON;

    /** Largest change of a mouse coordinate that a drag event applies */
    static const int MAXIMUM_DRAG_DELTA = 5;

    /**
    @return the angle, in radians, that an arrow key turns the camera: the
    narrower the field of view (in degrees), the smaller the angle
    */
    static double angleStepForFov(double fov);

    /**
    @return the distance one step farther: the step is a tenth of the order
    of magnitude of the distance, it doubles from one million on, and the
    result stops at ten million
    */
    static double augmentLogarithmic(double val);

    /**
    @return the distance one step closer, undoing `augmentLogarithmic`: it
    halves over ten million, and the result stops at 0.0001
    */
    static double diminishLogarithmic(double val);

    /**
    @return the field of view, in degrees, widened by the given number of
    steps: steps of 0.1 degrees under 0.1, of 1 degree under 1 and of 5
    degrees under 175 (a wider field of view stays)
    */
    static double widenFov(double fov, int steps);

    /**
    @return the field of view, in degrees, narrowed by the given number of
    steps: steps of 5 degrees over 5, of 1 degree over 1 and of 0.1 degrees
    over 0.1 (a narrower field of view stays)
    */
    static double narrowFov(double fov, int steps);

    /**
    Widens (for positive clicks) or narrows (for negative clicks) the view
    volume of the camera: a perspective camera changes its field of view,
    an orthogonal one divides (or multiplies) its zoom by twice the clicks.
    */
    static void changeViewVolume(Camera* camera, int clicks);

    /**
    Changes the view volume of the camera with the keys A and a (as one
    click of the wheel forward and backward), N and n (the near plane one
    step farther and closer), F and f (the same for the far plane) and p
    (switches between the perspective and the orthogonal projections).
    @return true for those keys; false, changing nothing, for the others
    */
    static bool changeViewVolumeWithKey(Camera* camera, int keycode);

    /**
    @return orthogonal for a perspective projection, perspective otherwise
    */
    static int otherProjectionMode(int projectionMode);

    /**
    @return the rotation with its Euler angles changed by the given angles
    (radians); the pitch stays between -90 and 90 degrees
    */
    static Matrix4x4d turned(const Matrix4x4d& R,
        double yawChange, double pitchChange, double rollChange);

    /**
    @return the axis of the rotation in the given column: 0 for front, 1
    for left and 2 for up
    */
    static Vector3Dd axis(const Matrix4x4d& R, int column);

    /**
    Places the camera at the eye position, at the distance of the focused
    position, and with the rotation (which gives its direction).
    */
    static void setPose(Camera* camera, const Vector3Dd& eyePosition,
        const Vector3Dd& focusedPosition, const Matrix4x4d& R);

    /**
    Moves the camera, and its focused position, by the given distances
    along the axes.
    @return the new focused position
    */
    static Vector3Dd translate(Camera* camera, double dx, double dy, double dz);

    /**
    @return the change of a mouse coordinate, limited to
    `MAXIMUM_DRAG_DELTA` in each direction
    */
    static int clampDragDelta(int delta);

    /**
    Moves the camera, and its focused position, against its left axis by
    `step` times the horizontal change of the mouse, and against its up
    axis by `step` times the vertical one.
    @return the new focused position
    */
    static Vector3Dd moveWithDrag(Camera* camera, int deltaX, int deltaY, double step);

    /**
    Moves the camera back along its front axis by `step` times the vertical
    change of the mouse (forward when the mouse goes up), and rolls it
    around that axis by 0.01 radians per unit of the horizontal change.
    */
    static void advanceWithDrag(Camera* camera, int deltaX, int deltaY, double step);
};

#endif
