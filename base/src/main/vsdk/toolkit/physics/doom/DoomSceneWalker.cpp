#include <cmath>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/doom/DoomMap.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapThing.h"
#include "vsdk/toolkit/physics/doom/DoomSceneWalker.h"

DoomPlayerMotion DoomSceneWalker::startMotion(const DoomMapCollision &collision, const DoomMap &map,
                                              const java::ArrayList<DoomMapThing> &things)
{
    int x;
    int y;
    int angle;
    DoomPlayerMotion::startOf(map, things, x, y, angle);
    return DoomPlayerMotion(collision, x, y, angle);
}

DoomSceneWalker::DoomSceneWalker(const DoomMap &map, const java::ArrayList<DoomMapThing> &things)
    : state(map), collision(map, state, true), motion(startMotion(collision, map, things))
{
}

int DoomSceneWalker::getTicsPerSecond() const
{
    return DoomPlayerMotion::TICS_PER_SECOND;
}

int DoomSceneWalker::getStatus() const
{
    return WALKING;
}

void DoomSceneWalker::tic(const WalkCommand &command)
{
    motion.tic(command);
}

/**
The view of the player, in the units of the map
*/
Vector3Dd DoomSceneWalker::getEyePosition() const
{
    const DoomBody &body = motion.getBody();
    const double unit = static_cast<double>(FixedPointDefs::FRACUNIT);
    return Vector3Dd(body.getX() / unit, body.getY() / unit, motion.getViewZ() / unit);
}

/**
The angle of the player (a binary angle) in radians
*/
double DoomSceneWalker::getYaw() const
{
    return static_cast<double>(motion.getBody().getAngle()) * 2.0 * std::acos(-1.0) / 4294967296.0;
}
