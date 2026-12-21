#ifndef __DOOM_LINE__
#define __DOOM_LINE__

#include "vsdk/toolkit/environment/geometry/doom/DoomLineFlag.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomLineSideIndex.h"

/**
A record of the LINEDEFS lump of Doom, Heretic and Strife: a wall between
two vertices, with a side towards each sector it separates. The flags, the
special and the tag are kept as numbers; each game gives them a meaning. The
flags that the engine uses are those of DoomLineFlag.
*/
class DoomLine
{
  private:
    int startVertex;
    int endVertex;
    int flags;
    int special;
    int tag;
    int frontSide;
    int backSide;

  public:
    DoomLine();

    DoomLine(int inStartVertex, int inEndVertex, int inFlags, int inSpecial, int inTag, int inFrontSide,
             int inBackSide);

    int getStartVertex() const;
    int getEndVertex() const;
    int getFlags() const;
    bool hasFlag(DoomLineFlag flag) const;
    int getSpecial() const;
    int getTag() const;
    int getFrontSide() const;
    int getBackSide() const;
    int getSide(int side) const;
    bool hasFrontSide() const;
    bool hasBackSide() const;
    bool hasSide(int side) const;
};

inline DoomLine::DoomLine()
    : startVertex(), endVertex(), flags(), special(), tag(),
      frontSide(DoomLineSideIndexUtil::getIndex(DoomLineSideIndex::NO_SIDE)),
      backSide(DoomLineSideIndexUtil::getIndex(DoomLineSideIndex::NO_SIDE))
{
}

inline DoomLine::DoomLine(int inStartVertex, int inEndVertex, int inFlags, int inSpecial, int inTag,
                          int inFrontSide, int inBackSide)
    : startVertex(inStartVertex), endVertex(inEndVertex), flags(inFlags), special(inSpecial), tag(inTag),
      frontSide(inFrontSide), backSide(inBackSide)
{
}

/**
Indices in DoomMap::getVertices()
*/
inline int DoomLine::getStartVertex() const
{
    return startVertex;
}

inline int DoomLine::getEndVertex() const
{
    return endVertex;
}

inline int DoomLine::getFlags() const
{
    return flags;
}

inline bool DoomLine::hasFlag(DoomLineFlag flag) const
{
    return DoomLineFlagUtil::isIn(flag, flags);
}

inline int DoomLine::getSpecial() const
{
    return special;
}

inline int DoomLine::getTag() const
{
    return tag;
}

/**
Indices in DoomMap::getLineSides(), or DoomLineSideIndex::NO_SIDE
*/
inline int DoomLine::getFrontSide() const
{
    return frontSide;
}

inline int DoomLine::getBackSide() const
{
    return backSide;
}

/**
The front side (0) or the back side (1)
*/
inline int DoomLine::getSide(int side) const
{
    return side == 0 ? frontSide : backSide;
}

inline bool DoomLine::hasFrontSide() const
{
    return frontSide != DoomLineSideIndexUtil::getIndex(DoomLineSideIndex::NO_SIDE);
}

inline bool DoomLine::hasBackSide() const
{
    return backSide != DoomLineSideIndexUtil::getIndex(DoomLineSideIndex::NO_SIDE);
}

/**
Whether it has its front side (0) or its back side (1)
*/
inline bool DoomLine::hasSide(int side) const
{
    return side == 0 ? hasFrontSide() : hasBackSide();
}

#endif
