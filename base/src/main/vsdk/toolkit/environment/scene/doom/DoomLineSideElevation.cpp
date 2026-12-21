#include <cmath>

#include "java/lang/Double.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMap.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapDynamicState.h"
#include "vsdk/toolkit/environment/scene/doom/DoomLineSideElevation.h"
#include "vsdk/toolkit/environment/scene/doom/DoomMapSurfaces.h"

constexpr int DoomLineSideElevation::SIDE_PARTS;

DoomLineSideElevation::DoomLineSideElevation(const DoomMap &map, const DoomMapMedia &media, int line, int side)
    : lineSide(map.getLines().get(line).getSide(side)), length(0.0), floor(0.0), ceiling(0.0), parts(), textureNames()
{
    const DoomLine &l = map.getLines().get(line);
    const Vector2Di &start = map.getVertices().get(side == 0 ? l.getStartVertex() : l.getEndVertex());
    const Vector2Di &end = map.getVertices().get(side == 0 ? l.getEndVertex() : l.getStartVertex());
    const DoomSector &sector = map.getSectors().get(map.getLineSector(line, side));
    length = distance(start, end.x(), end.y());
    floor = sector.getFloorHeight();
    ceiling = sector.getCeilingHeight();
    const DoomLineSide &record = map.getLineSides().get(lineSide);
    textureNames[DoomMapDynamicState::UPPER] = record.getUpperTexture();
    textureNames[DoomMapDynamicState::MIDDLE] = record.getMiddleTexture();
    textureNames[DoomMapDynamicState::LOWER] = record.getLowerTexture();
    const DoomMapSurfaces surfaces = DoomMapSurfaces::ofLineSide(map, media, line, side);
    for (int i = 0; i < surfaces.getSurfaceCount(); i++)
    {
        addPart(start, surfaces.getSurface(i));
    }
}

DoomLineSideElevation *DoomLineSideElevation::ofLineSide(const DoomMap &map, const DoomMapMedia &media, int lineSide)
{
    for (int i = 0; i < map.getLines().size(); i++)
    {
        const DoomLine &line = map.getLines().get(i);
        for (int side = 0; side < 2; side++)
        {
            if (line.hasSide(side) && line.getSide(side) == lineSide)
            {
                return new DoomLineSideElevation(map, media, i, side);
            }
        }
    }
    return nullptr;
}

double DoomLineSideElevation::distance(const Vector2Di &start, double x, double y)
{
    return std::sqrt((x - start.x()) * (x - start.x()) + (y - start.y()) * (y - start.y()));
}

/**
A quad of the wall (its corners go from the start at the bottom, as those of DoomMapSurfaces), cut to the floor and
the ceiling, which a sector behind with a higher floor or a lower ceiling may pass
*/
void DoomLineSideElevation::addPart(const Vector2Di &start, const DoomSurface &quad)
{
    const Vector3Dd &low = quad.getVertices().get(0);
    const Vector3Dd &high = quad.getVertices().get(2);
    const double bottom = low.z() > floor ? low.z() : floor;
    const double top = high.z() < ceiling ? high.z() : ceiling;
    if (top <= bottom)
    {
        return;
    }
    // The row goes down one texel for each map unit
    const double rowAtTheFloorOfTheMap = quad.getTexels().get(0).y + low.z();
    parts.add(DoomLineSideElevationPart(quad.getImage(), distance(start, low.x(), low.y()),
                                        distance(start, high.x(), high.y()), bottom, top, quad.getTexels().get(0).x,
                                        quad.getTexels().get(2).x, rowAtTheFloorOfTheMap - bottom,
                                        rowAtTheFloorOfTheMap - top, quad.isScrolling(), quad.getSidePart()));
}

double DoomLineSideElevation::getCenterOfSidePart(int sidePart) const
{
    double bottom = java::Double::NaN;
    double top = java::Double::NaN;
    for (int i = 0; i < parts.size(); i++)
    {
        const DoomLineSideElevationPart &part = parts.get(i);
        if (part.getSidePart() == sidePart)
        {
            bottom = java::Double::isNaN(bottom) || part.getBottom() < bottom ? part.getBottom() : bottom;
            top = java::Double::isNaN(top) || part.getTop() > top ? part.getTop() : top;
        }
    }
    return (bottom + top) / 2.0;
}
