#include "vsdk/toolkit/environment/geometry/doom/DoomMapVertexColumn.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/doom/DoomMap.h"

DoomMapVertexColumn::DoomMapVertexColumn()
    : index(0), position(), heights()
{
    heights.add(0);
}

DoomMapVertexColumn::DoomMapVertexColumn(int inIndex, const Vector2Di &inPosition,
                                         const java::ArrayList<int> &inHeights)
    : index(inIndex), position(inPosition), heights()
{
    for ( int i = 0; i < inHeights.size(); i++ ) {
        const int height = inHeights.get(i);
        int place = 0;
        while ( place < heights.size() && heights.get(place) < height ) {
            place++;
        }
        if ( place == heights.size() || heights.get(place) != height ) {
            heights.add(place, height);
        }
    }
}

java::ArrayList<DoomMapVertexColumn> DoomMapVertexColumn::columnsOf(const DoomMap &map)
{
    const int count = static_cast<int>(map.getVertices().size());
    java::ArrayList<java::ArrayList<int> > heights;
    for ( int i = 0; i < count; i++ ) {
        heights.add(java::ArrayList<int>());
    }
    for ( int i = 0; i < map.getLineSegments().size(); i++ ) {
        const DoomBspLineSegment &segment = map.getLineSegments().get(i);
        const int front = map.getLineSegmentFrontSector(i);
        const int back = map.getLineSegmentBackSector(i);
        addHeights(map, front, heights.get(segment.getStartVertex()));
        addHeights(map, back, heights.get(segment.getStartVertex()));
        addHeights(map, front, heights.get(segment.getEndVertex()));
        addHeights(map, back, heights.get(segment.getEndVertex()));
    }
    java::ArrayList<DoomMapVertexColumn> columns;
    for ( int i = 0; i < count; i++ ) {
        const Vector2Di &position = map.getVertices().get(i);
        if ( heights.get(i).isEmpty() && map.getLeaves().size() > 0 ) {
            addHeights(map, map.getLeafSector(map.leafAt(position)), heights.get(i));
        }
        if ( heights.get(i).isEmpty() ) {
            heights.get(i).add(0);
        }
        columns.add(DoomMapVertexColumn(i, position, heights.get(i)));
    }
    return columns;
}

void DoomMapVertexColumn::addHeights(const DoomMap &map, int sector, java::ArrayList<int> &heights)
{
    if ( sector == DoomMap::NO_SECTOR ) {
        return;
    }
    heights.add(map.getSectors().get(sector).getFloorHeight());
    heights.add(map.getSectors().get(sector).getCeilingHeight());
}

int DoomMapVertexColumn::getIndex() const
{
    return index;
}

const Vector2Di &DoomMapVertexColumn::getPosition() const
{
    return position;
}

int DoomMapVertexColumn::getHeightCount() const
{
    return static_cast<int>(heights.size());
}

int DoomMapVertexColumn::getHeight(int i) const
{
    return heights.get(i);
}

int DoomMapVertexColumn::getLowest() const
{
    return heights.get(0);
}

int DoomMapVertexColumn::getHighest() const
{
    return heights.get(heights.size() - 1);
}
