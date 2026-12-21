#ifndef __VSDK_DOOM_WALL__
#define __VSDK_DOOM_WALL__

#include "vsdk/toolkit/numericalAnalysis/fixedPointArithmetic/FixedPointDefs.h"
#include "vsdk/toolkit/common/linealAlgebra/Bounds2Di.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomDirectedLine.h"

/**
A line of a map as the physics of the Doom engine sees it, in fixed point:
its line, its box, its direction (DoomPlanarGeometry::slopeOf), its flags
(DoomLine) and the sectors in front of it and behind it
*/
class DoomWall
{
  public:
    static constexpr int NO_SECTOR = -1;

  private:
    DoomDirectedLine line;
    Bounds2Di box;
    int slope;
    int flags;
    int frontSector;
    int backSector;

  public:
    // Only used by ArrayList
    DoomWall();
    DoomWall(const DoomDirectedLine &inLine, const Bounds2Di &inBox, int inSlope, int inFlags, int inFrontSector,
             int inBackSector);

    const DoomDirectedLine &getLine() const;
    const Bounds2Di &getBox() const;
    int getSlope() const;
    int getFlags() const;
    int getFrontSector() const;
    int getBackSector() const;
};

inline DoomWall::DoomWall()
    : line(0, 0, 0, 0), box(), slope(0), flags(0), frontSector(NO_SECTOR), backSector(NO_SECTOR)
{
}

inline DoomWall::DoomWall(const DoomDirectedLine &inLine, const Bounds2Di &inBox, int inSlope, int inFlags,
                          int inFrontSector, int inBackSector)
    : line(inLine), box(inBox), slope(inSlope), flags(inFlags), frontSector(inFrontSector), backSector(inBackSector)
{
}

inline const DoomDirectedLine &DoomWall::getLine() const
{
    return line;
}

inline const Bounds2Di &DoomWall::getBox() const
{
    return box;
}

inline int DoomWall::getSlope() const
{
    return slope;
}

inline int DoomWall::getFlags() const
{
    return flags;
}

inline int DoomWall::getFrontSector() const
{
    return frontSector;
}

/**
NO_SECTOR for a one sided line
*/
inline int DoomWall::getBackSector() const
{
    return backSector;
}

#endif
