#ifndef __VSDK_DOOM_WALL_CROSSINGS__
#define __VSDK_DOOM_WALL_CROSSINGS__

/**
What follows the walls that a body crosses as it moves (the specials of
P_TryMove): DoomMapCollision tells it each wall whose side the center of
the body changed, with the side where it was
*/
class DoomWallCrossings
{
  public:
    virtual ~DoomWallCrossings();
    virtual void crossWall(int wall, int side) = 0;
};

inline DoomWallCrossings::~DoomWallCrossings()
{
}

#endif
