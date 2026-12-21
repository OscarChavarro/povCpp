#ifndef __DOOM_BSP_LINE_SEGMENT__
#define __DOOM_BSP_LINE_SEGMENT__

/**
A record of the SEGS lump: the part of a line that bounds a leaf of
the BSP. The angle is the binary angle of the direction from the start to
the end vertex, in the 16 bits of the lump (0x4000 is 90 degrees); the
offset is the distance, in map units, from the start of the side of the
line to the start of the line segment.
*/
class DoomBspLineSegment
{
  private:
    int startVertex;
    int endVertex;
    int angle;
    int line;
    int side;
    int offset;

  public:
    // Only used by ArrayList
    DoomBspLineSegment();

    DoomBspLineSegment(int inStartVertex, int inEndVertex, int inAngle, int inLine, int inSide, int inOffset);

    int getStartVertex() const;
    int getEndVertex() const;
    int getAngle() const;
    int getLine() const;
    int getSide() const;
    int getOffset() const;
};

inline DoomBspLineSegment::DoomBspLineSegment()
    : startVertex(), endVertex(), angle(), line(), side(), offset()
{
}

inline DoomBspLineSegment::DoomBspLineSegment(int inStartVertex, int inEndVertex, int inAngle, int inLine,
                                              int inSide, int inOffset)
    : startVertex(inStartVertex), endVertex(inEndVertex), angle(inAngle), line(inLine), side(inSide),
      offset(inOffset)
{
}

/**
Indices in DoomMap::getVertices()
*/
inline int DoomBspLineSegment::getStartVertex() const
{
    return startVertex;
}

inline int DoomBspLineSegment::getEndVertex() const
{
    return endVertex;
}

inline int DoomBspLineSegment::getAngle() const
{
    return angle;
}

/**
Index in DoomMap::getLines()
*/
inline int DoomBspLineSegment::getLine() const
{
    return line;
}

/**
0 when the seg runs along the front side of its line, 1 along the back side
*/
inline int DoomBspLineSegment::getSide() const
{
    return side;
}

inline int DoomBspLineSegment::getOffset() const
{
    return offset;
}

#endif
