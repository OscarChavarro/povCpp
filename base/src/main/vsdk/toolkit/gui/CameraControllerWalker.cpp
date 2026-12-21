#include <cmath>

#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/scene/SceneWalker.h"
#include "vsdk/toolkit/gui/CameraControllerWalker.h"

constexpr int CameraControllerWalker::FORWARD_MOVES[2];
constexpr int CameraControllerWalker::SIDE_MOVES[2];
constexpr int CameraControllerWalker::ANGLE_TURNS[3];

constexpr int CameraControllerWalker::SLOW_TURN_TICS;
constexpr int CameraControllerWalker::MAXIMUM_TICS_PER_TICK;
constexpr int CameraControllerWalker::MOUSE_TURN;
constexpr int CameraControllerWalker::WALK;
constexpr int CameraControllerWalker::RUN;

int CameraControllerWalker::clampMove(int move)
{
    if (move > WalkCommand::MAXIMUM_MOVE)
    {
        return WalkCommand::MAXIMUM_MOVE;
    }
    if (move < -WalkCommand::MAXIMUM_MOVE)
    {
        return -WalkCommand::MAXIMUM_MOVE;
    }
    return move;
}

CameraControllerWalker::CameraControllerWalker(Camera *inCamera, SceneWalker *inWalker)
    : camera(inCamera), walker(inWalker), flying(inCamera), forward(false), backward(false), turnLeft(false),
      turnRight(false), strafeLeft(false), strafeRight(false), running(false), strafing(false), alwaysRunning(false),
      turnHeld(0), mouseTurn(0), mouseMove(0), lastMouseX(0), lastMouseY(0), started(false), startTime(0.0), ticsDone(0),
      commandSource(nullptr)
{
    updateCamera();
}

void CameraControllerWalker::setCommandSource(WalkCommandSource *source)
{
    commandSource = source;
}

bool CameraControllerWalker::isFlying() const
{
    return walker->getStatus() == SceneWalker::NO_GROUND;
}

void CameraControllerWalker::setCamera(Camera *inCamera)
{
    camera = inCamera;
    flying.setCamera(inCamera);
    updateCamera();
}

/**
The moves of the one who walks are its own: the factor changes the flight
*/
void CameraControllerWalker::setDeltaMovement(double factor)
{
    flying.setDeltaMovement(factor);
}

bool CameraControllerWalker::setKey(const KeyEvent &keyEvent, bool down)
{
    running = (keyEvent.modifierMask & KeyEvent::MASK_SHIFT) != 0;
    strafing = (keyEvent.modifierMask & KeyEvent::MASK_ALT) != 0;
    switch (keyEvent.keycode)
    {
        case KeyEvent::KEY_UP:
        case KeyEvent::KEY_w:
        case KeyEvent::KEY_W:
            forward = down;
            return true;
        case KeyEvent::KEY_DOWN:
        case KeyEvent::KEY_s:
        case KeyEvent::KEY_S:
            backward = down;
            return true;
        case KeyEvent::KEY_LEFT:
            turnLeft = down;
            return true;
        case KeyEvent::KEY_RIGHT:
            turnRight = down;
            return true;
        case KeyEvent::KEY_a:
        case KeyEvent::KEY_A:
        case KeyEvent::KEY_COMMA:
            strafeLeft = down;
            return true;
        case KeyEvent::KEY_d:
        case KeyEvent::KEY_D:
        case KeyEvent::KEY_PERIOD:
            strafeRight = down;
            return true;
        case KeyEvent::KEY_CAPSLOCK:
            if (down)
            {
                alwaysRunning = !alwaysRunning;
            }
            return true;
        default:
            return false;
    }
}

bool CameraControllerWalker::processKeyPressedEvent(const KeyEvent &keyEvent)
{
    if (isFlying())
    {
        return flying.processKeyPressedEvent(keyEvent);
    }
    return setKey(keyEvent, true);
}

bool CameraControllerWalker::processKeyReleasedEvent(const KeyEvent &keyEvent)
{
    if (isFlying())
    {
        return flying.processKeyReleasedEvent(keyEvent);
    }
    return setKey(keyEvent, false);
}

bool CameraControllerWalker::processMousePressedEvent(const MouseEvent &e)
{
    if (isFlying())
    {
        return flying.processMousePressedEvent(e);
    }
    lastMouseX = e.getX();
    lastMouseY = e.getY();
    return true;
}

bool CameraControllerWalker::processMouseReleasedEvent(const MouseEvent &e)
{
    if (isFlying())
    {
        return flying.processMouseReleasedEvent(e);
    }
    return true;
}

bool CameraControllerWalker::processMouseClickedEvent(const MouseEvent &e)
{
    if (isFlying())
    {
        return flying.processMouseClickedEvent(e);
    }
    return false;
}

bool CameraControllerWalker::processMouseMovedEvent(const MouseEvent &e)
{
    if (isFlying())
    {
        return flying.processMouseMovedEvent(e);
    }
    lastMouseX = e.getX();
    lastMouseY = e.getY();
    return false;
}

bool CameraControllerWalker::processMouseDraggedEvent(const MouseEvent &e)
{
    if (isFlying())
    {
        return flying.processMouseDraggedEvent(e);
    }
    // To the right turns right, up walks forward
    mouseTurn -= (e.getX() - lastMouseX) * MOUSE_TURN;
    mouseMove -= e.getY() - lastMouseY;
    lastMouseX = e.getX();
    lastMouseY = e.getY();
    return true;
}

bool CameraControllerWalker::processMouseWheelEvent(const MouseEvent &e)
{
    if (isFlying())
    {
        return flying.processMouseWheelEvent(e);
    }
    return false;
}

WalkCommand CameraControllerWalker::buildCommand()
{
    const int speed = (running || alwaysRunning) ? RUN : WALK;
    int forwardMove = 0;
    int sideMove = 0;
    int angleTurn = 0;

    // The turns start slow, as with the keyboard of the engine
    if (turnLeft || turnRight)
    {
        turnHeld++;
    }
    else
    {
        turnHeld = 0;
    }
    const int turnSpeed = turnHeld < SLOW_TURN_TICS ? SLOW_TURN : speed;
    if (strafing)
    {
        if (turnRight)
        {
            sideMove += SIDE_MOVES[speed];
        }
        if (turnLeft)
        {
            sideMove -= SIDE_MOVES[speed];
        }
    }
    else
    {
        if (turnRight)
        {
            angleTurn -= ANGLE_TURNS[turnSpeed];
        }
        if (turnLeft)
        {
            angleTurn += ANGLE_TURNS[turnSpeed];
        }
    }
    if (forward)
    {
        forwardMove += FORWARD_MOVES[speed];
    }
    if (backward)
    {
        forwardMove -= FORWARD_MOVES[speed];
    }
    if (strafeRight)
    {
        sideMove += SIDE_MOVES[speed];
    }
    if (strafeLeft)
    {
        sideMove -= SIDE_MOVES[speed];
    }

    // The mouse moves of the tic
    angleTurn += mouseTurn;
    forwardMove += mouseMove;
    mouseTurn = 0;
    mouseMove = 0;
    // The turn is a short, as the angleturn of the engine
    return WalkCommand(clampMove(forwardMove), clampMove(sideMove), static_cast<short>(angleTurn));
}

/**
Runs the tics that are due at the given time, in seconds
*/
void CameraControllerWalker::tick(double inCurrentTime)
{
    if (isFlying())
    {
        flying.tick(inCurrentTime);
        return;
    }
    if (!started)
    {
        started = true;
        startTime = inCurrentTime;
        ticsDone = 0;
        return;
    }
    const long int due = static_cast<long int>((inCurrentTime - startTime) * walker->getTicsPerSecond());
    if (due - ticsDone > MAXIMUM_TICS_PER_TICK)
    {
        ticsDone = due - MAXIMUM_TICS_PER_TICK;
    }
    if (due <= ticsDone)
    {
        return;
    }
    // The tics stop at the one that stops the one who walks (the player leaves the map)
    for (; ticsDone < due && walker->getStatus() == SceneWalker::WALKING; ticsDone++)
    {
        if (commandSource == nullptr)
        {
            walker->tic(buildCommand());
            continue;
        }
        const WalkCommand *command = commandSource->nextCommand();
        if (command == nullptr)
        {
            break;
        }
        walker->tic(*command);
    }
    updateCamera();
}

void CameraControllerWalker::updateCamera()
{
    if (camera == nullptr || isFlying())
    {
        return;
    }
    const Vector3Dd eye = walker->getEyePosition();
    const double yaw = walker->getYaw();
    camera->setUpDirect(Vector3Dd(0, 0, 1));
    camera->setPosition(eye);
    camera->setFocusedPositionMaintainingOrthogonality(eye.add(Vector3Dd(std::cos(yaw), std::sin(yaw), 0.0)));
}
