#include "vsdk/toolkit/environment/scene/doom/DoomBspLineSegmentElevation.h"

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/doom/DoomMap.h"

constexpr double DoomBspLineSegmentElevation::SAME_PLACE;

DoomBspLineSegmentElevation::DoomBspLineSegmentElevation(const DoomMap &map, const DoomMapMedia &media,
                                                         int inLineSegment)
    : lineSegment(inLineSegment),
      offset(map.getLineSegments().get(inLineSegment).getOffset()),
      side(map, media, map.getLineSegments().get(inLineSegment).getLine(),
           map.getLineSegments().get(inLineSegment).getSide()),
      spanStart(0.0), spanEnd(0.0), cuts()
{
    const DoomBspLineSegment &seg = map.getLineSegments().get(inLineSegment);
    spanStart = positionOf(map, seg.getLine(), seg.getSide(), seg.getStartVertex());
    spanEnd = positionOf(map, seg.getLine(), seg.getSide(), seg.getEndVertex());
    for ( int i = 0; i < map.getLineSegments().size(); i++ ) {
        const DoomBspLineSegment &other = map.getLineSegments().get(i);
        if ( other.getLine() == seg.getLine() && other.getSide() == seg.getSide() ) {
            addCut(positionOf(map, seg.getLine(), seg.getSide(), other.getStartVertex()));
            addCut(positionOf(map, seg.getLine(), seg.getSide(), other.getEndVertex()));
        }
    }
    cuts.sort(nullptr);
}

double DoomBspLineSegmentElevation::positionOf(const DoomMap &map, int line, int sideOfLine, int vertex)
{
    const DoomLine &l = map.getLines().get(line);
    const Vector2Di &start = map.getVertices().get(sideOfLine == 0 ? l.getStartVertex() : l.getEndVertex());
    const Vector2Di &end = map.getVertices().get(sideOfLine == 0 ? l.getEndVertex() : l.getStartVertex());
    const Vector2Di &point = map.getVertices().get(vertex);
    const double alongX = end.x() - start.x();
    const double alongY = end.y() - start.y();
    const double length = java::Math::sqrt(alongX * alongX + alongY * alongY);
    if ( length <= 0.0 ) {
        return 0.0;
    }
    const double position = ((point.x() - start.x()) * alongX + (point.y() - start.y()) * alongY) / length;
    return position < 0.0 ? 0.0 : (position > length ? length : position);
}

void DoomBspLineSegmentElevation::addCut(double position)
{
    if ( position < SAME_PLACE || position > side.getLength() - SAME_PLACE ) {
        return;
    }
    for ( int i = 0; i < cuts.size(); i++ ) {
        if ( java::Math::abs(cuts.get(i) - position) < SAME_PLACE ) {
            return;
        }
    }
    cuts.add(position);
}
