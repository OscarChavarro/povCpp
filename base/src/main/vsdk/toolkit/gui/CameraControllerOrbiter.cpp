#include <cmath>
#include <cstdio>

#include "java/lang/Math.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/gui/CameraControllerOrbiter.h"

CameraControllerOrbiter::CameraControllerOrbiter(Camera* camera)
    : camera(camera), oldMouseX(0), oldMouseY(0), deltaMovement(0.25),
      pointOfInterest(0, 0, 0)
{
}

double CameraControllerOrbiter::getDeltaMovement() const
{
    return deltaMovement;
}

void CameraControllerOrbiter::setDeltaMovement(double val)
{
    deltaMovement = val;
}

Vector3Dd CameraControllerOrbiter::getPointOfInterest() const
{
    return pointOfInterest;
}

void CameraControllerOrbiter::setPointOfInterest(const Vector3Dd& pointOfInterest)
{
    this->pointOfInterest = pointOfInterest;
}

/**
Turns the camera position around the point of interest: by the pitch
change around its left axis, then by the yaw change around its up axis,
and makes it look at the point.
@return false, changing nothing, when the camera is at the point of
interest or would look along its up axis
*/
bool CameraControllerOrbiter::orbitAroundPointOfInterest(double yawDelta, double pitchDelta)
{
    Vector3Dd eyePosition = camera->getPosition();
    Vector3Dd offset = eyePosition.subtract(pointOfInterest);

    if ( offset.length() < 1e-9 ) {
        return false;
    }

    Matrix4x4d R = camera->getRotation();
    Vector3Dd axisLeft = axis(R, 1).normalized();
    Vector3Dd axisUp = axis(R, 2).normalized();

    if ( std::fabs(pitchDelta) > 0 ) {
        offset = Matrix4x4d().axisRotation(pitchDelta,
            axisLeft.x(), axisLeft.y(), axisLeft.z()).multiply(offset);
    }
    if ( std::fabs(yawDelta) > 0 ) {
        offset = Matrix4x4d().axisRotation(yawDelta,
            axisUp.x(), axisUp.y(), axisUp.z()).multiply(offset);
    }

    Vector3Dd newEyePosition = pointOfInterest.add(offset);
    Vector3Dd newFrontDirection =
        pointOfInterest.subtract(newEyePosition).normalized();
    if ( std::fabs(newFrontDirection.dotProduct(camera->getUp())) > 0.99999 ) {
        return false;
    }

    camera->setPosition(newEyePosition);
    camera->setFocusedPositionMaintainingOrthogonality(pointOfInterest);
    return true;
}

/**
Moves the camera by the given distances along the axes, and the point of
interest to its new focused position.
*/
void CameraControllerOrbiter::translateWithPointOfInterest(double dx, double dy, double dz)
{
    pointOfInterest = translate(camera, dx, dy, dz);
}

bool CameraControllerOrbiter::processKeyPressedEvent(const KeyEvent& keyEvent)
{
    double angleStep = angleStepForFov(camera->getFov());

    switch ( keyEvent.keycode ) {
      case KeyEvent::KEY_UP:
        return orbitAroundPointOfInterest(0, -angleStep);
      case KeyEvent::KEY_DOWN:
        return orbitAroundPointOfInterest(0, angleStep);
      case KeyEvent::KEY_LEFT:
        return orbitAroundPointOfInterest(angleStep, 0);
      case KeyEvent::KEY_RIGHT:
        return orbitAroundPointOfInterest(-angleStep, 0);
      case KeyEvent::KEY_S:
        setPose(camera, camera->getPosition(), camera->getFocusedPosition(),
            turned(camera->getRotation(), 0, 0, -java::Math::toRadians(5)));
        return true;
      case KeyEvent::KEY_s:
        setPose(camera, camera->getPosition(), camera->getFocusedPosition(),
            turned(camera->getRotation(), 0, 0, java::Math::toRadians(5)));
        return true;

      case KeyEvent::KEY_x:
        translateWithPointOfInterest(-deltaMovement, 0, 0);
        return true;
      case KeyEvent::KEY_X:
        translateWithPointOfInterest(deltaMovement, 0, 0);
        return true;
      case KeyEvent::KEY_y:
        translateWithPointOfInterest(0, -deltaMovement, 0);
        return true;
      case KeyEvent::KEY_Y:
        translateWithPointOfInterest(0, deltaMovement, 0);
        return true;
      case KeyEvent::KEY_z:
        translateWithPointOfInterest(0, 0, -deltaMovement);
        return true;
      case KeyEvent::KEY_Z:
        translateWithPointOfInterest(0, 0, deltaMovement);
        return true;

      case KeyEvent::KEY_i:
        fprintf(stdout, "%s\n", camera->toString().c_str());
        return false;

      default:
        return changeViewVolumeWithKey(camera, keyEvent.keycode);
    }
}

bool CameraControllerOrbiter::processKeyReleasedEvent(const KeyEvent&)
{
    return false;
}

bool CameraControllerOrbiter::processMousePressedEvent(const MouseEvent& e)
{
    oldMouseX = e.getX();
    oldMouseY = e.getY();
    return false;
}

bool CameraControllerOrbiter::processMouseReleasedEvent(const MouseEvent&)
{
    return false;
}

bool CameraControllerOrbiter::processMouseClickedEvent(const MouseEvent&)
{
    return false;
}

bool CameraControllerOrbiter::processMouseMovedEvent(const MouseEvent&)
{
    return false;
}

bool CameraControllerOrbiter::processMouseDraggedEvent(const MouseEvent& e)
{
    int deltaX = clampDragDelta(e.getX() - oldMouseX);
    int deltaY = clampDragDelta(e.getY() - oldMouseY);
    int modifiers = e.getModifiers();

    oldMouseX = e.getX();
    oldMouseY = e.getY();

    if ( (modifiers & MouseEvent::BUTTON1_DOWN_MASK) != 0 ) {
        return orbitAroundPointOfInterest(-0.01 * deltaX, 0.01 * deltaY);
    }
    if ( (modifiers & MouseEvent::BUTTON2_DOWN_MASK) != 0 ) {
        pointOfInterest = moveWithDrag(camera, deltaX, deltaY, deltaMovement / 5);
        return true;
    }
    if ( (modifiers & MouseEvent::BUTTON3_DOWN_MASK) != 0 ) {
        advanceWithDrag(camera, deltaX, deltaY, deltaMovement / 5);
        return true;
    }
    return false;
}

bool CameraControllerOrbiter::processMouseWheelEvent(const MouseEvent& e)
{
    changeViewVolume(camera, e.getClicks());
    return e.getClicks() != 0;
}

Camera* CameraControllerOrbiter::getCamera()
{
    return camera;
}

void CameraControllerOrbiter::setCamera(Camera* camera)
{
    this->camera = camera;
}
