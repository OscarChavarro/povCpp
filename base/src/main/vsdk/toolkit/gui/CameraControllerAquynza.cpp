#include <cstdio>

#include "java/lang/Math.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/gui/CameraControllerAquynza.h"

CameraControllerAquynza::CameraControllerAquynza(Camera* camera)
    : camera(camera), oldMouseX(0), oldMouseY(0), deltaMovement(0.25)
{
}

double CameraControllerAquynza::getDeltaMovement() const
{
    return deltaMovement;
}

void CameraControllerAquynza::setDeltaMovement(double val)
{
    deltaMovement = val;
}

/**
Turns the camera, in place, by the given changes of its Euler angles.
*/
void CameraControllerAquynza::turn(double yawChange, double pitchChange, double rollChange)
{
    setPose(camera, camera->getPosition(), camera->getFocusedPosition(),
        turned(camera->getRotation(), yawChange, pitchChange, rollChange));
}

bool CameraControllerAquynza::processKeyPressedEvent(const KeyEvent& keyEvent)
{
    double angleStep = angleStepForFov(camera->getFov());

    switch ( keyEvent.keycode ) {
      case KeyEvent::KEY_UP:
        turn(0, -angleStep, 0);
        return true;
      case KeyEvent::KEY_DOWN:
        turn(0, angleStep, 0);
        return true;
      case KeyEvent::KEY_LEFT:
        turn(angleStep, 0, 0);
        return true;
      case KeyEvent::KEY_RIGHT:
        turn(-angleStep, 0, 0);
        return true;
      case KeyEvent::KEY_S:
        turn(0, 0, -java::Math::toRadians(5));
        return true;
      case KeyEvent::KEY_s:
        turn(0, 0, java::Math::toRadians(5));
        return true;

      case KeyEvent::KEY_x:
        translate(camera, -deltaMovement, 0, 0);
        return true;
      case KeyEvent::KEY_X:
        translate(camera, deltaMovement, 0, 0);
        return true;
      case KeyEvent::KEY_y:
        translate(camera, 0, -deltaMovement, 0);
        return true;
      case KeyEvent::KEY_Y:
        translate(camera, 0, deltaMovement, 0);
        return true;
      case KeyEvent::KEY_z:
        translate(camera, 0, 0, -deltaMovement);
        return true;
      case KeyEvent::KEY_Z:
        translate(camera, 0, 0, deltaMovement);
        return true;

      case KeyEvent::KEY_i:
        fprintf(stdout, "%s\n", camera->toString().c_str());
        return false;

      default:
        return changeViewVolumeWithKey(camera, keyEvent.keycode);
    }
}

bool CameraControllerAquynza::processKeyReleasedEvent(const KeyEvent&)
{
    return false;
}

bool CameraControllerAquynza::processMousePressedEvent(const MouseEvent& e)
{
    oldMouseX = e.getX();
    oldMouseY = e.getY();
    return false;
}

bool CameraControllerAquynza::processMouseReleasedEvent(const MouseEvent&)
{
    return false;
}

bool CameraControllerAquynza::processMouseClickedEvent(const MouseEvent&)
{
    return false;
}

bool CameraControllerAquynza::processMouseMovedEvent(const MouseEvent&)
{
    return false;
}

/**
Turns the camera around its up axis by -0.01 radians per unit of the
horizontal change of the mouse, after turning it around its left axis by
0.01 radians per unit of the vertical change.
*/
void CameraControllerAquynza::turnWithDrag(int deltaX, int deltaY)
{
    Matrix4x4d R = camera->getRotation();
    Vector3Dd left = axis(R, 1);
    Vector3Dd up = axis(R, 2);

    R = Matrix4x4d().axisRotation(0.01 * deltaY,
        left.x(), left.y(), left.z()).multiply(R);
    R = Matrix4x4d().axisRotation(-0.01 * deltaX,
        up.x(), up.y(), up.z()).multiply(R);
    setPose(camera, camera->getPosition(), camera->getFocusedPosition(), R);
}

bool CameraControllerAquynza::processMouseDraggedEvent(const MouseEvent& e)
{
    int deltaX = clampDragDelta(e.getX() - oldMouseX);
    int deltaY = clampDragDelta(e.getY() - oldMouseY);
    int modifiers = e.getModifiers();

    oldMouseX = e.getX();
    oldMouseY = e.getY();

    if ( (modifiers & MouseEvent::BUTTON1_DOWN_MASK) != 0 ) {
        turnWithDrag(deltaX, deltaY);
        return true;
    }
    if ( (modifiers & MouseEvent::BUTTON2_DOWN_MASK) != 0 ) {
        moveWithDrag(camera, deltaX, deltaY, deltaMovement / 5);
        return true;
    }
    if ( (modifiers & MouseEvent::BUTTON3_DOWN_MASK) != 0 ) {
        advanceWithDrag(camera, deltaX, deltaY, deltaMovement / 5);
        return true;
    }
    return false;
}

bool CameraControllerAquynza::processMouseWheelEvent(const MouseEvent& e)
{
    changeViewVolume(camera, e.getClicks());
    return e.getClicks() != 0;
}

Camera* CameraControllerAquynza::getCamera()
{
    return camera;
}

void CameraControllerAquynza::setCamera(Camera* camera)
{
    this->camera = camera;
}
