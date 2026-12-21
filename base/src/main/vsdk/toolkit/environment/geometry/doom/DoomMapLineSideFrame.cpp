#include "vsdk/toolkit/environment/geometry/doom/DoomMapLineSideFrame.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/doom/DoomMap.h"

DoomMapLineSideFrame::DoomMapLineSideFrame()
    : lineSide(0), sector(0), frame()
{
}

DoomMapLineSideFrame::DoomMapLineSideFrame(int inLineSide, int inSector, const DoomMapLineFrame &inFrame)
    : lineSide(inLineSide), sector(inSector), frame(inFrame)
{
}

java::ArrayList<DoomMapLineSideFrame> DoomMapLineSideFrame::framesOf(const DoomMap &map)
{
    java::ArrayList<DoomMapLineSideFrame> frames;
    for ( int i = 0; i < map.getLines().size(); i++ ) {
        const DoomLine &line = map.getLines().get(i);
        for ( int side = 0; side < 2; side++ ) {
            if ( !line.hasSide(side) ) {
                continue;
            }
            const int sector = map.getLineSector(i, side);
            const int start = side == 0 ? line.getStartVertex() : line.getEndVertex();
            const int end = side == 0 ? line.getEndVertex() : line.getStartVertex();
            java::ArrayList<int> heights;
            heights.add(map.getSectors().get(sector).getFloorHeight());
            heights.add(map.getSectors().get(sector).getCeilingHeight());
            frames.add(DoomMapLineSideFrame(line.getSide(side), sector, DoomMapLineFrame(i,
                DoomMapVertexColumn(start, map.getVertices().get(start), heights),
                DoomMapVertexColumn(end, map.getVertices().get(end), heights))));
        }
    }
    return frames;
}

DoomMapLineSideFrame DoomMapLineSideFrame::ofLineSegment(const DoomMap &map, int lineSegment)
{
    const DoomBspLineSegment &seg = map.getLineSegments().get(lineSegment);
    const int sector = map.getLineSegmentFrontSector(lineSegment);
    java::ArrayList<int> heights;
    heights.add(map.getSectors().get(sector).getFloorHeight());
    heights.add(map.getSectors().get(sector).getCeilingHeight());
    return DoomMapLineSideFrame(map.getLines().get(seg.getLine()).getSide(seg.getSide()), sector,
        DoomMapLineFrame(seg.getLine(),
            DoomMapVertexColumn(seg.getStartVertex(), map.getVertices().get(seg.getStartVertex()), heights),
            DoomMapVertexColumn(seg.getEndVertex(), map.getVertices().get(seg.getEndVertex()), heights)));
}

java::ArrayList<DoomMapLineSideFrame> DoomMapLineSideFrame::framesOfLineSegments(const DoomMap &map)
{
    java::ArrayList<DoomMapLineSideFrame> frames;
    for ( int i = 0; i < map.getLineSegments().size(); i++ ) {
        frames.add(ofLineSegment(map, i));
    }
    return frames;
}

int DoomMapLineSideFrame::getLineSide() const
{
    return lineSide;
}

int DoomMapLineSideFrame::getSector() const
{
    return sector;
}

const DoomMapLineFrame &DoomMapLineSideFrame::getFrame() const
{
    return frame;
}
