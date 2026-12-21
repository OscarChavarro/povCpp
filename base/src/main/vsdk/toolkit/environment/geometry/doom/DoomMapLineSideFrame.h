#ifndef __DOOM_MAP_LINE_SIDE_FRAME__
#define __DOOM_MAP_LINE_SIDE_FRAME__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapLineFrame.h"

class DoomMap;

/**
An oriented edge of a map of the Doom engine in its 3D model: one side of a line (a record of the SIDEDEFS lump), run in
the direction that leaves its sector at the right. A line is a segment between two vertices; as the boundary of the
sectors beside it, it has one edge for each one, as the two half edges of a boundary representation: the front side runs
from the start to the end of the line, and the back side from the end to the start.

The frame of the edge (DoomMapLineFrame) starts and ends in the order of the edge, and has only the heights of the floor
and of the ceiling of its sector.

C++ port of Java's `vsdk.toolkit.environment.geometry.doom.DoomMapLineSideFrame`.
C++ port note: the default one, which the lists need, is the side 0 of the sector 0 with the default frame.
*/
class DoomMapLineSideFrame {
  private:
    int lineSide;
    int sector;
    DoomMapLineFrame frame;

  public:
    // Only used by ArrayList
    DoomMapLineSideFrame();

    /**
    @param inLineSide the index of the side in DoomMap::getLineSides()
    @param inSector the index of its sector in DoomMap::getSectors()
    @param inFrame the frame of its line, in the direction of the edge
    */
    DoomMapLineSideFrame(int inLineSide, int inSector, const DoomMapLineFrame &inFrame);

    /**
    The edges of all the lines of a map, in the order of the lines, the front one first. A WAD may save room with a side
    that several lines share: it has an edge in each one of them.
    */
    static java::ArrayList<DoomMapLineSideFrame> framesOf(const DoomMap &map);

    /**
    The oriented edge of a line segment (DoomBspLineSegment): the part of the edge of the side of its line that it runs
    along, from its start to its end vertex, which has the sector of that side at its right
    @param lineSegment the index of the line segment in DoomMap::getLineSegments()
    */
    static DoomMapLineSideFrame ofLineSegment(const DoomMap &map, int lineSegment);

    /**
    The oriented edges of all the line segments of a map, in their order
    */
    static java::ArrayList<DoomMapLineSideFrame> framesOfLineSegments(const DoomMap &map);

    int getLineSide() const;
    int getSector() const;
    const DoomMapLineFrame &getFrame() const;
};

#endif
