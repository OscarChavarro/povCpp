#include "java/lang/Math.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/gui/CameraController.h"

const double CameraController::EPSILON = 0.0001;

double CameraController::angleStepForFov(double fov)
{
    if ( fov > 90 ) return java::Math::toRadians(10);
    if ( fov > 45 ) return java::Math::toRadians(5);
    if ( fov > 15 ) return java::Math::toRadians(2.5);
    if ( fov > 5 ) return java::Math::toRadians(1);
    return java::Math::toRadians(0.1);
}

double CameraController::augmentLogarithmic(double val)
{
    if ( val < 0.001 ) return val + 0.0001;
    if ( val < 0.01 ) return val + 0.001;
    if ( val < 0.1 - EPSILON ) return val + 0.01;
    if ( val < 1 - EPSILON ) return val + 0.1;
    if ( val < 10 - EPSILON ) return val + 1;
    if ( val < 100 - EPSILON ) return val + 10;
    if ( val < 1000 - EPSILON ) return val + 100;
    if ( val < 10000 - EPSILON ) return val + 1000;
    if ( val < 100000 - EPSILON ) return val + 10000;
    if ( val < 1000000 - EPSILON ) return val + 100000;
    if ( val < 10000000 - EPSILON ) return val * 2;
    return 10000000;
}

double CameraController::diminishLogarithmic(double val)
{
    if ( val > 10000000 + EPSILON ) return val / 2;
    if ( val > 1000000 + EPSILON ) return val - 1000000;
    if ( val > 100000 + EPSILON ) return val - 100000;
    if ( val > 10000 + EPSILON ) return val - 10000;
    if ( val > 1000 + EPSILON ) return val - 1000;
    if ( val > 100 + EPSILON ) return val - 100;
    if ( val > 10 + EPSILON ) return val - 10;
    if ( val > 1 + EPSILON ) return val - 1;
    if ( val > 0.1 + EPSILON ) return val - 0.1;
    if ( val > 0.01 + EPSILON ) return val - 0.01;
    if ( val > 0.001 + EPSILON ) return val - 0.001;
    if ( val > 0.0001 + EPSILON ) return val - 0.0001;
    return 0.0001;
}

double CameraController::widenFov(double fov, int steps)
{
    if ( fov < 0.1 - EPSILON ) return fov + 0.1 * steps;
    if ( fov < 1 - EPSILON ) return fov + steps;
    if ( fov < 175 - EPSILON ) return fov + 5 * steps;
    return fov;
}

double CameraController::narrowFov(double fov, int steps)
{
    if ( fov > 5 + EPSILON ) return fov - 5 * steps;
    if ( fov > 1 + EPSILON ) return fov - steps;
    if ( fov > 0.1 + EPSILON ) return fov - 0.1 * steps;
    return fov;
}

void CameraController::changeViewVolume(Camera* camera, int clicks)
{
    bool orthogonal =
        camera->getProjectionMode() == Camera::PROJECTION_MODE_ORTHOGONAL;
    if ( clicks > 0 ) {
        if ( orthogonal ) {
            camera->setOrthogonalZoom(camera->getOrthogonalZoom() / (2 * clicks));
        }
        else {
            camera->setFov(widenFov(camera->getFov(), clicks));
        }
    }
    else if ( clicks < 0 ) {
        if ( orthogonal ) {
            camera->setOrthogonalZoom(camera->getOrthogonalZoom() * (-2 * clicks));
        }
        else {
            camera->setFov(narrowFov(camera->getFov(), -clicks));
        }
    }
}

bool CameraController::changeViewVolumeWithKey(Camera* camera, int keycode)
{
    switch ( keycode ) {
      case KeyEvent::KEY_A:
        changeViewVolume(camera, 1);
        return true;
      case KeyEvent::KEY_a:
        changeViewVolume(camera, -1);
        return true;
      case KeyEvent::KEY_N:
        camera->setNearPlaneDistance(augmentLogarithmic(camera->getNearPlaneDistance()));
        return true;
      case KeyEvent::KEY_n:
        camera->setNearPlaneDistance(diminishLogarithmic(camera->getNearPlaneDistance()));
        return true;
      case KeyEvent::KEY_F:
        camera->setFarPlaneDistance(augmentLogarithmic(camera->getFarPlaneDistance()));
        return true;
      case KeyEvent::KEY_f:
        camera->setFarPlaneDistance(diminishLogarithmic(camera->getFarPlaneDistance()));
        return true;
      case KeyEvent::KEY_p:
        camera->setProjectionMode(otherProjectionMode(camera->getProjectionMode()));
        return true;
      default:
        return false;
    }
}

int CameraController::otherProjectionMode(int projectionMode)
{
    if ( projectionMode == Camera::PROJECTION_MODE_PERSPECTIVE ) {
        return Camera::PROJECTION_MODE_ORTHOGONAL;
    }
    return Camera::PROJECTION_MODE_PERSPECTIVE;
}

Matrix4x4d CameraController::turned(const Matrix4x4d& R,
    double yawChange, double pitchChange, double rollChange)
{
    double yaw = R.obtainEulerYawAngle() + yawChange;
    double pitch = R.obtainEulerPitchAngle() + pitchChange;
    double roll = R.obtainEulerRollAngle() + rollChange;

    if ( pitch < java::Math::toRadians(-90) ) {
        pitch = java::Math::toRadians(-90);
    }
    if ( pitch > java::Math::toRadians(90) ) {
        pitch = java::Math::toRadians(90);
    }
    return R.eulerAnglesRotation(yaw, pitch, roll);
}

Vector3Dd CameraController::axis(const Matrix4x4d& R, int column)
{
    return Vector3Dd(R.get(0, column), R.get(1, column), R.get(2, column));
}

void CameraController::setPose(Camera* camera, const Vector3Dd& eyePosition,
    const Vector3Dd& focusedPosition, const Matrix4x4d& R)
{
    camera->setPosition(eyePosition);
    camera->setFocusedPositionMaintainingOrthogonality(focusedPosition);
    camera->setRotation(R);
}

Vector3Dd CameraController::translate(Camera* camera, double dx, double dy, double dz)
{
    Vector3Dd eyePosition = camera->getPosition();
    Vector3Dd focusedPosition = camera->getFocusedPosition();
    eyePosition = Vector3Dd(eyePosition.x() + dx,
        eyePosition.y() + dy, eyePosition.z() + dz);
    focusedPosition = Vector3Dd(focusedPosition.x() + dx,
        focusedPosition.y() + dy, focusedPosition.z() + dz);
    setPose(camera, eyePosition, focusedPosition, camera->getRotation());
    return focusedPosition;
}

int CameraController::clampDragDelta(int delta)
{
    if ( delta > MAXIMUM_DRAG_DELTA ) return MAXIMUM_DRAG_DELTA;
    if ( delta < -MAXIMUM_DRAG_DELTA ) return -MAXIMUM_DRAG_DELTA;
    return delta;
}

Vector3Dd CameraController::moveWithDrag(Camera* camera, int deltaX, int deltaY, double step)
{
    Matrix4x4d R = camera->getRotation();
    Vector3Dd left = axis(R, 1);
    Vector3Dd up = axis(R, 2);
    Vector3Dd eyePosition = camera->getPosition()
        .subtract(left.multiply(step * deltaX))
        .subtract(up.multiply(step * deltaY));
    Vector3Dd focusedPosition = camera->getFocusedPosition()
        .subtract(left.multiply(step * deltaX))
        .subtract(up.multiply(step * deltaY));
    setPose(camera, eyePosition, focusedPosition, R);
    return focusedPosition;
}

void CameraController::advanceWithDrag(Camera* camera, int deltaX, int deltaY, double step)
{
    Matrix4x4d R = camera->getRotation();
    Vector3Dd front = axis(R, 0);
    Vector3Dd eyePosition = camera->getPosition()
        .subtract(front.multiply(step * deltaY));
    Matrix4x4d roll = Matrix4x4d().axisRotation(0.01 * deltaX,
        front.x(), front.y(), front.z());
    setPose(camera, eyePosition, camera->getFocusedPosition(),
        roll.multiply(R));
}
