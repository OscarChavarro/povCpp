#include "vsdk/toolkit/environment/geometry/doom/DoomMapLineFrame.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/doom/DoomMap.h"

DoomMapLineFrame::DoomMapLineFrame()
    : index(0), start(), end()
{
}

DoomMapLineFrame::DoomMapLineFrame(int inIndex, const DoomMapVertexColumn &inStart, const DoomMapVertexColumn &inEnd)
    : index(inIndex), start(inStart), end(inEnd)
{
}

java::ArrayList<DoomMapLineFrame> DoomMapLineFrame::framesOf(const DoomMap &map)
{
    java::ArrayList<DoomMapLineFrame> frames;
    for ( int i = 0; i < map.getLines().size(); i++ ) {
        const DoomLine &line = map.getLines().get(i);
        java::ArrayList<int> heights;
        for ( int side = 0; side < 2; side++ ) {
            const int sector = map.getLineSector(i, side);
            if ( sector != DoomMap::NO_SECTOR ) {
                heights.add(map.getSectors().get(sector).getFloorHeight());
                heights.add(map.getSectors().get(sector).getCeilingHeight());
            }
        }
        if ( heights.isEmpty() ) {
            heights.add(0);
        }
        const Vector2Di &startPosition = map.getVertices().get(line.getStartVertex());
        const Vector2Di &endPosition = map.getVertices().get(line.getEndVertex());
        frames.add(DoomMapLineFrame(i,
            DoomMapVertexColumn(line.getStartVertex(), startPosition, heights),
            DoomMapVertexColumn(line.getEndVertex(), endPosition, heights)));
    }
    return frames;
}

int DoomMapLineFrame::getIndex() const
{
    return index;
}

const DoomMapVertexColumn &DoomMapLineFrame::getStart() const
{
    return start;
}

const DoomMapVertexColumn &DoomMapLineFrame::getEnd() const
{
    return end;
}

int DoomMapLineFrame::getHeightCount() const
{
    return start.getHeightCount();
}

int DoomMapLineFrame::getHeight(int i) const
{
    return start.getHeight(i);
}
