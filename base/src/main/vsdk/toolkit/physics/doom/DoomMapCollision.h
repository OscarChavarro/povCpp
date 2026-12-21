#ifndef __VSDK_DOOM_MAP_COLLISION__
#define __VSDK_DOOM_MAP_COLLISION__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/numericalAnalysis/fixedPointArithmetic/FixedPointDefs.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomLineBlockGrid.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomBspNode.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomDirectedLine.h"
#include "vsdk/toolkit/physics/doom/DoomBody.h"
#include "vsdk/toolkit/physics/doom/DoomPlacement.h"
#include "vsdk/toolkit/physics/doom/DoomWall.h"
#include "vsdk/toolkit/physics/doom/DoomWallCrossings.h"

class DoomMap;
class DoomMapDynamicState;

/**
The walls of a map that stop a body, as the Doom engine clips the moves of
the player (P_CheckPosition, P_TryMove and P_SlideMove, over the block
map): the one sided lines, the lines that block, the steps up of more than
24 units and the openings lower than the body.  The things of the map are
not obstacles.  Through the two sided walls (throughTwoSidedWalls), only the
one sided lines stop the body: a line with a sector behind it does not stop
it whatever its opening (a closed door, a step, a window), and the body
walks on the floor of the sector where it is.  It keeps its own copy of the
walls of the map, which do not change, and reads the heights of the floors
and the ceilings from a state of the map, which must outlive it: a move
changes the body that it receives
*/
class DoomMapCollision
{
  private:
    // The size of a block of the block map, in fixed point: 128 units
    static constexpr int MAP_BLOCK_SHIFT = FixedPointDefs::FRACBITS + 7;
    static constexpr int MAP_BLOCK_SIZE = 1 << MAP_BLOCK_SHIFT;
    // From fixed point to the fraction of a block in fixed point
    static constexpr int MAP_BLOCK_TO_FRACTION = MAP_BLOCK_SHIFT - FixedPointDefs::FRACBITS;
    // The most blocks that a trace crosses
    static constexpr int MAXIMUM_TRACE_BLOCKS = 64;
    // What a slide keeps away from the wall that stops it
    static constexpr fixed_t SLIDE_MARGIN = 0x800;

    /**
    The sector of a side of a line, or NO_SECTOR when it has no such side
    */
    static int sectorOfSide(const DoomMap &map, int side);

    /**
    Whether a wall crosses a box (the tests of PIT_CheckLine before the ones of
    the openings)
    */
    static bool touches(const DoomWall &wall, const Bounds2Di &box);

  public:
    // The highest step up that a body climbs
    static constexpr fixed_t MAXIMUM_STEP = 24 * FixedPointDefs::FRACUNIT;

  private:
    const DoomMapDynamicState &state;
    bool throughTwoSidedWalls;
    java::ArrayList<DoomWall> walls;
    java::ArrayList<int> subSectorSectors;
    java::ArrayList<DoomBspNode> nodes;
    DoomLineBlockGrid blockMap;

    /**
    The origin of the block map, in fixed point
    */
    fixed_t blockOriginX() const;
    fixed_t blockOriginY() const;
    bool hasBlock(int column, int row) const;
    /**
    P_LineOpening: the top, the bottom and the lowest floor of the opening
    of a two sided wall
    */
    void opening(const DoomWall &wall, fixed_t &top, fixed_t &bottom, fixed_t &lowFloor) const;
    /**
    PIT_CheckLine for the player: false when the wall stops the box
    */
    bool checkWall(const DoomWall &wall, const Bounds2Di &box, fixed_t &floorZ, fixed_t &ceilingZ,
                   fixed_t &dropOffZ) const;
    /**
    P_CheckPosition, adding to touched (when it is not null) the walls that
    the box touches and do not stop it
    */
    DoomPlacement place(fixed_t x, fixed_t y, fixed_t radius, java::ArrayList<int> *touched) const;
    /**
    P_PathTraverse: the walls that a trace crosses, with the fractions of
    the trace where it crosses them
    */
    void intercepts(fixed_t x1, fixed_t y1, fixed_t x2, fixed_t y2, java::ArrayList<fixed_t> &fractions,
                    java::ArrayList<int> &crossed) const;
    /**
    P_PathTraverse with PTR_SlideTraverse: the nearest wall that stops the
    body along a trace, when it is nearer than bestFraction
    */
    void traceSlide(const DoomBody &body, fixed_t x1, fixed_t y1, fixed_t x2, fixed_t y2, fixed_t &bestFraction,
                    int &bestWall) const;
    /**
    Whether the body stops at a wall crossed by its slide
    */
    bool stopsSlide(const DoomBody &body, const DoomWall &wall) const;
    /**
    P_HitSlideLine: the move along the wall
    */
    void slideAlong(const DoomBody &body, const DoomWall &wall, fixed_t &moveX, fixed_t &moveY) const;
    void stairStep(DoomBody &body, DoomWallCrossings *crossings) const;

  public:
    /**
    The walls of a map: with inThroughTwoSidedWalls, only its one sided lines
    stop a body
    */
    DoomMapCollision(const DoomMap &map, const DoomMapDynamicState &inState, bool inThroughTwoSidedWalls = false);

    /**
    The sector of the sub sector where a point is (R_PointInSubsector)
    */
    int sectorAt(fixed_t x, fixed_t y) const;
    fixed_t getFloorZ(int sector) const;
    fixed_t getCeilingZ(int sector) const;
    long int getWallCount() const;
    const DoomWall &getWall(long int i) const;

    /**
    What a body of the given radius finds at a position
    */
    DoomPlacement checkPosition(fixed_t x, fixed_t y, fixed_t radius) const;
    /**
    Moves the body to a position when it fits there; false when it stays.
    The crossings, when they are not null, hear of the walls crossed
    */
    bool tryMove(DoomBody &body, fixed_t x, fixed_t y, DoomWallCrossings *crossings = nullptr) const;
    /**
    Moves the body along the walls that stop its momentum, and changes its
    momentum to the one along them
    */
    void slideMove(DoomBody &body, DoomWallCrossings *crossings = nullptr) const;
    /**
    P_ThingHeightClip, after a floor or a ceiling moved: the floor and the
    ceiling where the body is, with the body on its floor when it stood on
    it, or else under its ceiling; false when the body does not fit there
    */
    bool clipHeight(DoomBody &body) const;
    /**
    The walls that a trace from (x1, y1) to (x2, y2) crosses, from the
    nearest one (P_PathTraverse and P_TraverseIntercepts)
    */
    java::ArrayList<int> wallsAlong(fixed_t x1, fixed_t y1, fixed_t x2, fixed_t y2) const;
    /**
    The height of the opening of a wall (P_LineOpening), 0 for a one sided
    wall
    */
    fixed_t getOpeningHeight(int wall) const;
};

inline long int DoomMapCollision::getWallCount() const
{
    return walls.size();
}

inline const DoomWall &DoomMapCollision::getWall(long int i) const
{
    return walls.get(i);
}

#endif
