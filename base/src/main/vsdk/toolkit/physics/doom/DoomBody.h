#ifndef __VSDK_DOOM_BODY__
#define __VSDK_DOOM_BODY__

#include "vsdk/toolkit/numericalAnalysis/fixedPointArithmetic/FixedPointDefs.h"
#include "vsdk/toolkit/numericalAnalysis/lookUpTables/LookUpTableTrigonometricDefs.h"

/**
A body that moves on a map of the Doom engine, as the object of the player:
its position, its momentum, the angle it faces, its size and the floor and
the ceiling that it found at its position.  All of it is in the fixed point
of the engine, in map units
*/
class DoomBody
{
  private:
    fixed_t x;
    fixed_t y;
    fixed_t z;
    fixed_t momentumX;
    fixed_t momentumY;
    fixed_t momentumZ;
    angle_t angle;
    fixed_t radius;
    fixed_t height;
    fixed_t floorZ;
    fixed_t ceilingZ;

  public:
    DoomBody(fixed_t inX, fixed_t inY, angle_t inAngle, fixed_t inRadius, fixed_t inHeight, fixed_t inFloorZ,
             fixed_t inCeilingZ);

    fixed_t getX() const;
    fixed_t getY() const;
    fixed_t getZ() const;
    fixed_t getMomentumX() const;
    fixed_t getMomentumY() const;
    fixed_t getMomentumZ() const;
    angle_t getAngle() const;
    fixed_t getRadius() const;
    fixed_t getHeight() const;
    fixed_t getFloorZ() const;
    fixed_t getCeilingZ() const;

    void moveTo(fixed_t inX, fixed_t inY, fixed_t inFloorZ, fixed_t inCeilingZ);
    void setZ(fixed_t inZ);
    void setMomentum(fixed_t inX, fixed_t inY);
    void setMomentumZ(fixed_t inZ);
    void setAngle(angle_t inAngle);
};

/**
A body at rest standing on the floor
*/
inline DoomBody::DoomBody(fixed_t inX, fixed_t inY, angle_t inAngle, fixed_t inRadius, fixed_t inHeight,
                          fixed_t inFloorZ, fixed_t inCeilingZ)
    : x(inX), y(inY), z(inFloorZ), momentumX(0), momentumY(0), momentumZ(0), angle(inAngle), radius(inRadius),
      height(inHeight), floorZ(inFloorZ), ceilingZ(inCeilingZ)
{
}

inline fixed_t DoomBody::getX() const
{
    return x;
}

inline fixed_t DoomBody::getY() const
{
    return y;
}

inline fixed_t DoomBody::getZ() const
{
    return z;
}

inline fixed_t DoomBody::getMomentumX() const
{
    return momentumX;
}

inline fixed_t DoomBody::getMomentumY() const
{
    return momentumY;
}

inline fixed_t DoomBody::getMomentumZ() const
{
    return momentumZ;
}

inline angle_t DoomBody::getAngle() const
{
    return angle;
}

inline fixed_t DoomBody::getRadius() const
{
    return radius;
}

inline fixed_t DoomBody::getHeight() const
{
    return height;
}

inline fixed_t DoomBody::getFloorZ() const
{
    return floorZ;
}

inline fixed_t DoomBody::getCeilingZ() const
{
    return ceilingZ;
}

/**
Puts the body at a new position of the plane, with the floor and the
ceiling found there
*/
inline void DoomBody::moveTo(fixed_t inX, fixed_t inY, fixed_t inFloorZ, fixed_t inCeilingZ)
{
    x = inX;
    y = inY;
    floorZ = inFloorZ;
    ceilingZ = inCeilingZ;
}

inline void DoomBody::setZ(fixed_t inZ)
{
    z = inZ;
}

inline void DoomBody::setMomentum(fixed_t inX, fixed_t inY)
{
    momentumX = inX;
    momentumY = inY;
}

inline void DoomBody::setMomentumZ(fixed_t inZ)
{
    momentumZ = inZ;
}

inline void DoomBody::setAngle(angle_t inAngle)
{
    angle = inAngle;
}

#endif
