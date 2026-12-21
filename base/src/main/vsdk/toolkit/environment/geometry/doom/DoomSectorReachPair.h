#ifndef __DOOM_SECTOR_REACH_PAIR__
#define __DOOM_SECTOR_REACH_PAIR__

#include "vsdk/toolkit/common/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapLineFrame.h"

class DoomBspLeafPolygons;
class DoomMap;
class DoomSector;

/**
An ordered pair of different sectors of a map of the Doom engine, a cell of
the matrix of its REJECT lump (DoomSectorReachRejectionTable): the sector
where a monster is (from, the row) and the sector of its target (to, the
column), with what the matrix says of them and where each sector is.

The place of a sector is its center, the centroid of the area of its sub
sectors (the convex polygons of DoomBspLeafPolygons), at the middle of the
height between its floor and its ceiling; a sector without area has the mean
of the ends of its lines instead. The sight line is the segment between both
centers, as a frame of one height at each end (DoomMapLineFrame) whose ends
have the indexes of the sectors, so that it is drawn as a line of the map
with their numbers.

C++ port of Java's `vsdk.toolkit.environment.geometry.doom.DoomSectorReachPair`.
*/
class DoomSectorReachPair
{
  private:
    int from;
    int to;
    bool covered;
    bool rejected;
    Vector2Dd fromCenter;
    Vector2Dd toCenter;
    int fromHeight;
    int toHeight;

    static Vector2Dd calculateLineCenter(const DoomMap &map, int sector);
    static int middleHeightOf(const DoomSector &sector);
    static DoomMapVertexColumn columnOf(int sector, const Vector2Dd &center, int height);

  public:
    /**
    PRE: isValid(map, from, to)
    @param inFrom the index of the sector where the monster is, among the sectors of the map
    @param inTo the index of the sector of its target
    */
    DoomSectorReachPair(const DoomMap &map, int inFrom, int inTo);

    /**
    Whether a pair is a cell of the matrix that a viewer may show: two different sectors of the map
    */
    static bool isValid(const DoomMap &map, int from, int to);

    int getFrom() const;
    int getTo() const;

    /**
    Whether the REJECT lump has the bit of the pair (a shorter lump than the sectors need does not)
    */
    bool isCovered() const;

    /**
    Whether the bit of the pair is set: the engine does not check the line of sight from one sector to the other
    */
    bool isRejected() const;

    const Vector2Dd &getFromCenter() const;
    const Vector2Dd &getToCenter() const;

    /**
    The segment from the center of the first sector to the center of the second one, each end at the middle height of
    its sector and with the index of its sector
    */
    DoomMapLineFrame getSightLine() const;

    /**
    The centroid of the area of the sub sectors of a sector, or the mean of the ends of its lines when they have no
    area, or the origin when it has neither
    @param sector the index of the sector among the sectors of the map
    */
    static Vector2Dd calculateSectorCenter(const DoomMap &map, const DoomBspLeafPolygons &polygons, int sector);
};

inline int DoomSectorReachPair::getFrom() const
{
    return from;
}

inline int DoomSectorReachPair::getTo() const
{
    return to;
}

inline bool DoomSectorReachPair::isCovered() const
{
    return covered;
}

inline bool DoomSectorReachPair::isRejected() const
{
    return rejected;
}

inline const Vector2Dd &DoomSectorReachPair::getFromCenter() const
{
    return fromCenter;
}

inline const Vector2Dd &DoomSectorReachPair::getToCenter() const
{
    return toCenter;
}

#endif
