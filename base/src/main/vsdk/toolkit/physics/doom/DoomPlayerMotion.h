#ifndef __VSDK_DOOM_PLAYER_MOTION__
#define __VSDK_DOOM_PLAYER_MOTION__

#include "vsdk/toolkit/numericalAnalysis/fixedPointArithmetic/FixedPointDefs.h"
#include "vsdk/toolkit/numericalAnalysis/lookUpTables/LookUpTableTrigonometricDefs.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/environment/scene/WalkCommand.h"
#include "vsdk/toolkit/physics/doom/DoomBody.h"
#include "vsdk/toolkit/physics/doom/DoomWallCrossings.h"

class DoomMap;
class DoomMapCollision;
class DoomMapThing;

/**
The player of the Doom engine walking on a map, one tic (1/35 s) at a
time, as P_PlayerThink and P_MobjThinker move it: the commands turn it and
thrust it while it stands on the floor, the friction stops it, the gravity
takes it down, the walls stop it or it slides along them, it climbs steps of
24 units with a smooth rise of the view, and the view bobs as it walks.
The walls that it crosses go to a DoomWallCrossings, and the floors and the
ceilings that move change its height (clipHeight).  No things, no damage
*/
class DoomPlayerMotion
{
  private:
    /**
    The body of a player at the start: on the floor of its sector
    */
    static DoomBody startBody(const DoomMapCollision &collision, int x, int y, int angleInDegrees);

  public:
    static constexpr int TICS_PER_SECOND = 35;
    // The size of the player and the height of its eyes over its feet
    static constexpr fixed_t RADIUS = 16 * FixedPointDefs::FRACUNIT;
    static constexpr fixed_t HEIGHT = 56 * FixedPointDefs::FRACUNIT;
    static constexpr fixed_t VIEW_HEIGHT = 41 * FixedPointDefs::FRACUNIT;
    // The highest bob of the view: 16 units
    static constexpr fixed_t MAXIMUM_BOB = 0x100000;
    // The fastest move of a body in a tic, along each axis
    static constexpr fixed_t MAXIMUM_MOVE = 30 * FixedPointDefs::FRACUNIT;
    static constexpr fixed_t GRAVITY = FixedPointDefs::FRACUNIT;
    static constexpr fixed_t FRICTION = 0xe800;
    static constexpr fixed_t STOP_SPEED = 0x1000;

  private:
    const DoomMapCollision &collision;
    DoomBody body;
    fixed_t viewHeight;
    fixed_t deltaViewHeight;
    fixed_t viewZ;
    fixed_t bob;
    int levelTime;
    // The tics that the player waits after a teleport
    int reactionTime;
    // Whether the player stood on the floor at its last move
    bool grounded;

    /**
    P_Thrust
    */
    void thrust(angle_t angle, fixed_t move);
    /**
    P_MovePlayer: true when the player stands on the floor
    */
    bool movePlayer(const WalkCommand &command);
    /**
    P_CalcHeight
    */
    void calculateHeight(bool onGround);
    /**
    P_XYMovement
    */
    void moveOnThePlane(const WalkCommand &command, DoomWallCrossings *crossings);
    /**
    P_ZMovement
    */
    void moveUpAndDown();

  public:
    /**
    The player where it starts: on the floor of the sector of a point of the
    map (in map units), facing the angle of its thing (degrees, as the
    engine rounds them to multiples of 45).  The collision must outlive it
    */
    DoomPlayerMotion(const DoomMapCollision &inCollision, int x, int y, int angleInDegrees);
    /**
    The start of the first player of a map (its thing, in map units and degrees), or the middle of the map
    facing east
    */
    static void startOf(const DoomMap &map, const java::ArrayList<DoomMapThing> &things, int &x, int &y, int &angle);

    // The tics that the player does not move after a teleport
    static constexpr int TELEPORT_REACTION_TIME = 18;
    /**
    P_PlayerThink: turns the player, thrusts it and moves its view
    */
    void think(const WalkCommand &command);
    /**
    P_MobjThinker: moves the player on the plane and up and down, and ends
    the tic.  The crossings, when they are not null, hear of the walls
    crossed
    */
    void move(const WalkCommand &command, DoomWallCrossings *crossings);
    /**
    A whole tic: think() and move() with no crossings
    */
    void tic(const WalkCommand &command);
    /**
    P_Teleport for the player: to a point (fixed point) on its floor,
    facing an angle, stopped, and still for TELEPORT_REACTION_TIME tics
    */
    void teleport(fixed_t x, fixed_t y, angle_t angle);
    /**
    P_ThingHeightClip, after a floor or a ceiling moved; false when the
    player does not fit where it is
    */
    bool clipHeight();

    const DoomBody &getBody() const;
    fixed_t getViewZ() const;
    fixed_t getViewHeight() const;
    fixed_t getBob() const;
    int getLevelTime() const;
};

inline const DoomBody &DoomPlayerMotion::getBody() const
{
    return body;
}

/**
The height of the eyes, with the bob
*/
inline fixed_t DoomPlayerMotion::getViewZ() const
{
    return viewZ;
}

inline fixed_t DoomPlayerMotion::getViewHeight() const
{
    return viewHeight;
}

inline fixed_t DoomPlayerMotion::getBob() const
{
    return bob;
}

/**
The tics since the player started
*/
inline int DoomPlayerMotion::getLevelTime() const
{
    return levelTime;
}

#endif
