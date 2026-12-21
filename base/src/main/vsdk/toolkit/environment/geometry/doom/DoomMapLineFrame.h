#ifndef __DOOM_MAP_LINE_FRAME__
#define __DOOM_MAP_LINE_FRAME__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapVertexColumn.h"

class DoomMap;

/**
A line of a map of the Doom engine in its 3D model. A record of the LINEDEFS lump is a segment of the plan between two
vertices, without heights; in 3D it is an upright frame: the segment at each different height of the floor and of the
ceiling of the sectors at its sides, and a vertical line at each of its two ends, from the lowest height to the highest
one. The ends are columns (DoomMapVertexColumn) with the heights of the line, which may be less than those of the
vertex, where other lines meet.

C++ port of Java's `vsdk.toolkit.environment.geometry.doom.DoomMapLineFrame`.
C++ port note: the default one, which the lists need, is a line 0 from the default column to itself.
*/
class DoomMapLineFrame {
  private:
    int index;
    DoomMapVertexColumn start;
    DoomMapVertexColumn end;

  public:
    DoomMapLineFrame();

    /**
    @param inIndex the index of the line in DoomMap::getLines()
    @param inStart the vertex where the line starts, with the heights of the line
    @param inEnd the vertex where the line ends, with the same heights
    */
    DoomMapLineFrame(int inIndex, const DoomMapVertexColumn &inStart, const DoomMapVertexColumn &inEnd);

    /**
    The frames of all the lines of a map, in their order. A line without sides is at the height 0.
    */
    static java::ArrayList<DoomMapLineFrame> framesOf(const DoomMap &map);

    int getIndex() const;
    const DoomMapVertexColumn &getStart() const;
    const DoomMapVertexColumn &getEnd() const;

    /**
    The number of horizontal segments of the frame
    */
    int getHeightCount() const;
    int getHeight(int i) const;
};

#endif
