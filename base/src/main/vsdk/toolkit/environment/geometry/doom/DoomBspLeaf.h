#ifndef __DOOM_BSP_LEAF__
#define __DOOM_BSP_LEAF__

/**
A record of the SSECTORS lump: a convex leaf of the BSP, bounded by
consecutive line segments of the SEGS lump.
*/
class DoomBspLeaf
{
  private:
    int lineSegmentCount;
    int firstLineSegment;

  public:
    // Only used by ArrayList
    DoomBspLeaf();

    DoomBspLeaf(int inLineSegmentCount, int inFirstLineSegment);

    int getLineSegmentCount() const;
    int getFirstLineSegment() const;
};

inline DoomBspLeaf::DoomBspLeaf()
    : lineSegmentCount(), firstLineSegment()
{
}

inline DoomBspLeaf::DoomBspLeaf(int inLineSegmentCount, int inFirstLineSegment)
    : lineSegmentCount(inLineSegmentCount), firstLineSegment(inFirstLineSegment)
{
}

inline int DoomBspLeaf::getLineSegmentCount() const
{
    return lineSegmentCount;
}

/**
Index in DoomMap::getLineSegments()
*/
inline int DoomBspLeaf::getFirstLineSegment() const
{
    return firstLineSegment;
}

#endif
