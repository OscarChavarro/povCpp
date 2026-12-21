#ifndef __VSDK_DOOM_PLANAR_GEOMETRY__
#define __VSDK_DOOM_PLANAR_GEOMETRY__

#include "vsdk/toolkit/common/linealAlgebra/Bounds2Di.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomDirectedLine.h"
#include "vsdk/toolkit/numericalAnalysis/lookUpTables/LookUpTableTrigonometricDefs.h"

/**
Geometric queries on the map plane, in the fixed point of the Doom engine.
They only depend on their parameters: the physics, the sound, the
artificial intelligence and the renderers use them, and they give exactly
the results of the original games, so demos stay in sync.
*/
class DoomPlanarGeometry
{
  public:
    // The directions of a line, to classify boxes against it
    static constexpr int HORIZONTAL = 0;
    static constexpr int VERTICAL = 1;
    static constexpr int POSITIVE = 2;
    static constexpr int NEGATIVE = 3;

    /**
    Angle of the vector from (x1, y1) to (x2, y2); 0 when both points are
    the same one.
    */
    static angle_t pointToAngle(fixed_t x1, fixed_t y1, fixed_t x2, fixed_t y2);

    /**
    Length of the segment from (x1, y1) to (x2, y2).
    */
    static fixed_t pointToDist(fixed_t x1, fixed_t y1, fixed_t x2, fixed_t y2);

    /**
    Side of the line that passes through (lineX, lineY) with the direction
    (lineDx, lineDy) where the point (x, y) is: 0 (front) or 1 (back).
    */
    static int pointOnSide(fixed_t x, fixed_t y, fixed_t lineX, fixed_t lineY, fixed_t lineDx, fixed_t lineDy);

    /**
    An estimation of the distance of a vector, which is not exact
    */
    static fixed_t aproxDistance(fixed_t dx, fixed_t dy);

    /**
    The direction (HORIZONTAL, VERTICAL, POSITIVE or NEGATIVE) of a line
    */
    static int slopeOf(fixed_t dx, fixed_t dy);

    /**
    Side of the line of a wall, from (lineX, lineY) along (lineDx, lineDy),
    where the point (x, y) is: 0 (front) or 1 (back).  It is not
    pointOnSide: it is less precise, and the engine uses both.
    */
    static int pointOnLineSide(fixed_t x, fixed_t y, fixed_t lineX, fixed_t lineY, fixed_t lineDx, fixed_t lineDy);

    /**
    Side of the infinite line of a wall, of the given direction (slopeOf),
    where the box is: 0, 1, or -1 when the box crosses the line
    */
    static int boxOnLineSide(const Bounds2Di &box, fixed_t lineX, fixed_t lineY, fixed_t lineDx, fixed_t lineDy,
                             int slope);

    /**
    Side of a line where the point (x, y) is: 0 (front) or 1 (back)
    */
    static int pointOnDivlineSide(fixed_t x, fixed_t y, const DoomDirectedLine *line);

    /**
    The fraction of the first line where it crosses the second one; 0 when
    they are parallel
    */
    static fixed_t interceptVector(const DoomDirectedLine *v2, const DoomDirectedLine *v1);
};

#endif
