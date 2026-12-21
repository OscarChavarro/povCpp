#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/doom/DoomMap.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapThing.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapThingType.h"
#include "vsdk/toolkit/numericalAnalysis/fixedPointArithmetic/FixedPoint.h"
#include "vsdk/toolkit/numericalAnalysis/lookUpTables/LookUpTableTrigonometric.h"
#include "vsdk/toolkit/physics/doom/DoomMapCollision.h"
#include "vsdk/toolkit/physics/doom/DoomPlayerMotion.h"

constexpr int DoomPlayerMotion::TICS_PER_SECOND;
constexpr fixed_t DoomPlayerMotion::RADIUS;
constexpr fixed_t DoomPlayerMotion::HEIGHT;
constexpr fixed_t DoomPlayerMotion::VIEW_HEIGHT;
constexpr fixed_t DoomPlayerMotion::MAXIMUM_BOB;
constexpr fixed_t DoomPlayerMotion::MAXIMUM_MOVE;
constexpr fixed_t DoomPlayerMotion::GRAVITY;
constexpr fixed_t DoomPlayerMotion::FRICTION;
constexpr fixed_t DoomPlayerMotion::STOP_SPEED;
constexpr int DoomPlayerMotion::TELEPORT_REACTION_TIME;

void DoomPlayerMotion::startOf(const DoomMap &map, const java::ArrayList<DoomMapThing> &things, int &x, int &y,
                               int &angle)
{
    for (long int i = 0; i < things.size(); i++)
    {
        if (things.get(i).getThingType() == DoomMapThingType::PLAYER_1_START)
        {
            x = things.get(i).getPosition().x();
            y = things.get(i).getPosition().y();
            angle = things.get(i).getAngle();
            return;
        }
    }
    const java::ArrayList<Vector2Di> &vertices = map.getVertices();
    int left = 0;
    int right = 0;
    int bottom = 0;
    int top = 0;
    for (long int i = 0; i < vertices.size(); i++)
    {
        const Vector2Di &vertex = vertices.get(i);
        left = i == 0 || vertex.x() < left ? vertex.x() : left;
        right = i == 0 || vertex.x() > right ? vertex.x() : right;
        bottom = i == 0 || vertex.y() < bottom ? vertex.y() : bottom;
        top = i == 0 || vertex.y() > top ? vertex.y() : top;
    }
    x = (left + right) / 2;
    y = (bottom + top) / 2;
    angle = 0;
}

DoomBody DoomPlayerMotion::startBody(const DoomMapCollision &collision, int x, int y, int angleInDegrees)
{
    const fixed_t fixedX = x << FixedPointDefs::FRACBITS;
    const fixed_t fixedY = y << FixedPointDefs::FRACBITS;
    const int sector = collision.sectorAt(fixedX, fixedY);
    const fixed_t floorZ = sector < 0 ? 0 : collision.getFloorZ(sector);
    const fixed_t ceilingZ = sector < 0 ? DoomPlayerMotion::HEIGHT : collision.getCeilingZ(sector);
    return DoomBody(fixedX, fixedY, LookUpTableTrigonometricDefs::ANG45 * (angleInDegrees / 45), DoomPlayerMotion::RADIUS,
                    DoomPlayerMotion::HEIGHT, floorZ, ceilingZ);
}

DoomPlayerMotion::DoomPlayerMotion(const DoomMapCollision &inCollision, int x, int y, int angleInDegrees)
    : collision(inCollision), body(startBody(inCollision, x, y, angleInDegrees)), viewHeight(VIEW_HEIGHT),
      deltaViewHeight(0), viewZ(0), bob(0), levelTime(0), reactionTime(0), grounded(true)
{
    viewZ = body.getZ() + viewHeight;
}

void DoomPlayerMotion::thrust(angle_t angle, fixed_t move)
{
    angle >>= LookUpTableTrigonometricDefs::ANGLETOFINESHIFT;
    body.setMomentum(body.getMomentumX() + FixedPoint::fixedMul(move, LookUpTableTrigonometric::getFinecosine()[angle]),
                     body.getMomentumY() + FixedPoint::fixedMul(move, LookUpTableTrigonometric::finesine[angle]));
}

bool DoomPlayerMotion::movePlayer(const WalkCommand &command)
{
    body.setAngle(body.getAngle() + (static_cast<angle_t>(command.getTurn()) << FixedPointDefs::FRACBITS));
    // The player only controls its move while it stands on the floor
    const bool onGround = body.getZ() <= body.getFloorZ();
    if (command.getForwardMove() != 0 && onGround)
    {
        thrust(body.getAngle(), command.getForwardMove() * 2048);
    }
    if (command.getSideMove() != 0 && onGround)
    {
        thrust(body.getAngle() - LookUpTableTrigonometricDefs::ANG90, command.getSideMove() * 2048);
    }
    return onGround;
}

void DoomPlayerMotion::calculateHeight(bool onGround)
{
    // The bob of the walk, which a game also uses (the swing of a weapon)
    bob = FixedPoint::fixedMul(body.getMomentumX(), body.getMomentumX()) +
          FixedPoint::fixedMul(body.getMomentumY(), body.getMomentumY());
    bob >>= 2;
    if (bob > MAXIMUM_BOB)
    {
        bob = MAXIMUM_BOB;
    }
    if (!onGround)
    {
        viewZ = body.getZ() + viewHeight;
        return;
    }
    const int angle = (LookUpTableTrigonometricDefs::FINEANGLES / 20 * levelTime) & LookUpTableTrigonometricDefs::FINEMASK;
    const fixed_t bobOffset = FixedPoint::fixedMul(bob / 2, LookUpTableTrigonometric::finesine[angle]);

    // The view goes back to its height after a step or a fall
    viewHeight += deltaViewHeight;
    if (viewHeight > VIEW_HEIGHT)
    {
        viewHeight = VIEW_HEIGHT;
        deltaViewHeight = 0;
    }
    if (viewHeight < VIEW_HEIGHT / 2)
    {
        viewHeight = VIEW_HEIGHT / 2;
        if (deltaViewHeight <= 0)
        {
            deltaViewHeight = 1;
        }
    }
    if (deltaViewHeight != 0)
    {
        deltaViewHeight += FixedPointDefs::FRACUNIT / 4;
        if (deltaViewHeight == 0)
        {
            deltaViewHeight = 1;
        }
    }
    viewZ = body.getZ() + viewHeight + bobOffset;
    if (viewZ > body.getCeilingZ() - 4 * FixedPointDefs::FRACUNIT)
    {
        viewZ = body.getCeilingZ() - 4 * FixedPointDefs::FRACUNIT;
    }
}

void DoomPlayerMotion::moveOnThePlane(const WalkCommand &command, DoomWallCrossings *crossings)
{
    fixed_t momentumX = body.getMomentumX();
    fixed_t momentumY = body.getMomentumY();
    momentumX = momentumX > MAXIMUM_MOVE ? MAXIMUM_MOVE : (momentumX < -MAXIMUM_MOVE ? -MAXIMUM_MOVE : momentumX);
    momentumY = momentumY > MAXIMUM_MOVE ? MAXIMUM_MOVE : (momentumY < -MAXIMUM_MOVE ? -MAXIMUM_MOVE : momentumY);
    body.setMomentum(momentumX, momentumY);

    // Long moves go in halves
    fixed_t moveX = momentumX;
    fixed_t moveY = momentumY;
    do
    {
        fixed_t tryX;
        fixed_t tryY;
        if (moveX > MAXIMUM_MOVE / 2 || moveY > MAXIMUM_MOVE / 2)
        {
            tryX = body.getX() + moveX / 2;
            tryY = body.getY() + moveY / 2;
            moveX >>= 1;
            moveY >>= 1;
        }
        else
        {
            tryX = body.getX() + moveX;
            tryY = body.getY() + moveY;
            moveX = 0;
            moveY = 0;
        }
        if (!collision.tryMove(body, tryX, tryY, crossings))
        {
            collision.slideMove(body, crossings);
        }
    } while (moveX != 0 || moveY != 0);

    // No friction in the air
    if (body.getZ() > body.getFloorZ())
    {
        return;
    }
    if (body.getMomentumX() > -STOP_SPEED && body.getMomentumX() < STOP_SPEED && body.getMomentumY() > -STOP_SPEED &&
        body.getMomentumY() < STOP_SPEED && command.getForwardMove() == 0 && command.getSideMove() == 0)
    {
        body.setMomentum(0, 0);
    }
    else
    {
        body.setMomentum(FixedPoint::fixedMul(body.getMomentumX(), FRICTION),
                         FixedPoint::fixedMul(body.getMomentumY(), FRICTION));
    }
}

void DoomPlayerMotion::moveUpAndDown()
{
    // A smooth step up: the view stays where it was and rises
    if (body.getZ() < body.getFloorZ())
    {
        viewHeight -= body.getFloorZ() - body.getZ();
        deltaViewHeight = (VIEW_HEIGHT - viewHeight) >> 3;
    }
    body.setZ(body.getZ() + body.getMomentumZ());
    if (body.getZ() <= body.getFloorZ())
    {
        if (body.getMomentumZ() < 0)
        {
            // A hard landing squats the view for a moment
            if (body.getMomentumZ() < -GRAVITY * 8)
            {
                deltaViewHeight = body.getMomentumZ() >> 3;
            }
            body.setMomentumZ(0);
        }
        body.setZ(body.getFloorZ());
    }
    else if (body.getMomentumZ() == 0)
    {
        body.setMomentumZ(-GRAVITY * 2);
    }
    else
    {
        body.setMomentumZ(body.getMomentumZ() - GRAVITY);
    }
    if (body.getZ() + body.getHeight() > body.getCeilingZ())
    {
        if (body.getMomentumZ() > 0)
        {
            body.setMomentumZ(0);
        }
        body.setZ(body.getCeilingZ() - body.getHeight());
    }
}

void DoomPlayerMotion::think(const WalkCommand &command)
{
    // After a teleport the player stays still a while
    if (reactionTime > 0)
    {
        reactionTime--;
    }
    else
    {
        grounded = movePlayer(command);
    }
    calculateHeight(grounded);
}

void DoomPlayerMotion::move(const WalkCommand &command, DoomWallCrossings *crossings)
{
    if (body.getMomentumX() != 0 || body.getMomentumY() != 0)
    {
        moveOnThePlane(command, crossings);
    }
    if (body.getZ() != body.getFloorZ() || body.getMomentumZ() != 0)
    {
        moveUpAndDown();
    }
    levelTime++;
}

void DoomPlayerMotion::tic(const WalkCommand &command)
{
    think(command);
    move(command, nullptr);
}

void DoomPlayerMotion::teleport(fixed_t x, fixed_t y, angle_t angle)
{
    // P_TeleportMove takes the floor and the ceiling of the sector of the point
    const int sector = collision.sectorAt(x, y);
    const fixed_t floorZ = sector < 0 ? body.getFloorZ() : collision.getFloorZ(sector);
    const fixed_t ceilingZ = sector < 0 ? body.getCeilingZ() : collision.getCeilingZ(sector);
    body.moveTo(x, y, floorZ, ceilingZ);
    body.setZ(floorZ);
    viewZ = body.getZ() + viewHeight;
    reactionTime = TELEPORT_REACTION_TIME;
    body.setAngle(angle);
    body.setMomentum(0, 0);
    body.setMomentumZ(0);
}

bool DoomPlayerMotion::clipHeight()
{
    return collision.clipHeight(body);
}
