#include "vsdk/toolkit/environment/geometry/doom/DoomSectorReachPair.h"

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/doom/DoomBspLeafPolygons.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMap.h"

DoomSectorReachPair::DoomSectorReachPair(const DoomMap &map, int inFrom, int inTo)
    : from(inFrom), to(inTo), covered(false), rejected(false), fromCenter(), toCenter(), fromHeight(0), toHeight(0)
{
    const DoomSectorReachRejectionTable &table = map.getSectorReachRejectionTable();
    const DoomBspLeafPolygons polygons(map);
    covered = table.getSectorCount() == map.getSectors().size() && table.covers(from, to);
    rejected = covered && table.isRejected(from, to);
    fromCenter = calculateSectorCenter(map, polygons, from);
    toCenter = calculateSectorCenter(map, polygons, to);
    fromHeight = middleHeightOf(map.getSectors().get(from));
    toHeight = middleHeightOf(map.getSectors().get(to));
}

bool DoomSectorReachPair::isValid(const DoomMap &map, int from, int to)
{
    const int count = static_cast<int>(map.getSectors().size());
    return from >= 0 && to >= 0 && from < count && to < count && from != to;
}

DoomMapLineFrame DoomSectorReachPair::getSightLine() const
{
    return DoomMapLineFrame(-1, columnOf(from, fromCenter, fromHeight), columnOf(to, toCenter, toHeight));
}

Vector2Dd DoomSectorReachPair::calculateSectorCenter(const DoomMap &map, const DoomBspLeafPolygons &polygons,
                                                     int sector)
{
    double area = 0.0;
    double x = 0.0;
    double y = 0.0;
    for ( int leaf = 0; leaf < map.getLeaves().size() && leaf < polygons.getPolygonCount(); leaf++ ) {
        if ( map.getLeafSector(leaf) != sector ) {
            continue;
        }
        const java::ArrayList<Vector2Dd> &polygon = polygons.getPolygon(leaf);
        for ( int i = 0; i < polygon.size(); i++ ) {
            const Vector2Dd &a = polygon.get(i);
            const Vector2Dd &b = polygon.get((i + 1) % polygon.size());
            const double cross = a.x * b.y - b.x * a.y;
            area += cross;
            x += (a.x + b.x) * cross;
            y += (a.y + b.y) * cross;
        }
    }
    if ( java::Math::abs(area) > 1.0e-9 ) {
        return Vector2Dd(x / (3.0 * area), y / (3.0 * area));
    }
    return calculateLineCenter(map, sector);
}

Vector2Dd DoomSectorReachPair::calculateLineCenter(const DoomMap &map, int sector)
{
    double x = 0.0;
    double y = 0.0;
    int count = 0;
    for ( int i = 0; i < map.getLines().size(); i++ ) {
        if ( map.getLineSector(i, 0) != sector && map.getLineSector(i, 1) != sector ) {
            continue;
        }
        const DoomLine &line = map.getLines().get(i);
        const Vector2Di &start = map.getVertices().get(line.getStartVertex());
        const Vector2Di &end = map.getVertices().get(line.getEndVertex());
        x += start.x() + end.x();
        y += start.y() + end.y();
        count += 2;
    }
    return count == 0 ? Vector2Dd(0.0, 0.0) : Vector2Dd(x / count, y / count);
}

int DoomSectorReachPair::middleHeightOf(const DoomSector &sector)
{
    return (sector.getFloorHeight() + sector.getCeilingHeight()) / 2;
}

DoomMapVertexColumn DoomSectorReachPair::columnOf(int sector, const Vector2Dd &center, int height)
{
    java::ArrayList<int> heights;
    heights.add(height);
    return DoomMapVertexColumn(sector,
        Vector2Di(static_cast<int>(java::Math::round(center.x)), static_cast<int>(java::Math::round(center.y))),
        heights);
}
