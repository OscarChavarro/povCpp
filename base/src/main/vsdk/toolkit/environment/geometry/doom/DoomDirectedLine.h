#ifndef __VSDK_DOOM_DIV_LINE__
#define __VSDK_DOOM_DIV_LINE__

#include "vsdk/toolkit/numericalAnalysis/fixedPointArithmetic/FixedPointDefs.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector2Di.h"

/**
A line of the map plane in fixed point, given by one of its points and its
direction: a trace, a partition or the line of a wall
*/
class DoomDirectedLine
{
  private:
    Vector2Di origin;
    Vector2Di direction;

  public:
    DoomDirectedLine(fixed_t inX, fixed_t inY, fixed_t inDirectionX, fixed_t inDirectionY);

    fixed_t getX() const;
    fixed_t getY() const;
    fixed_t getDirectionX() const;
    fixed_t getDirectionY() const;
};

inline DoomDirectedLine::DoomDirectedLine(fixed_t inX, fixed_t inY, fixed_t inDirectionX, fixed_t inDirectionY)
    : origin(inX, inY), direction(inDirectionX, inDirectionY)
{
}

inline fixed_t DoomDirectedLine::getX() const
{
    return origin.x();
}

inline fixed_t DoomDirectedLine::getY() const
{
    return origin.y();
}

inline fixed_t DoomDirectedLine::getDirectionX() const
{
    return direction.x();
}

inline fixed_t DoomDirectedLine::getDirectionY() const
{
    return direction.y();
}

#endif
