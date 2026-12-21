#include <cmath>

#include "vsdk/toolkit/environment/scene/doom/DoomMapSurfaces.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapDynamicState.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomBspLeafPolygons.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomLineSpecial.h"
#include "vsdk/toolkit/media/doom/DoomMapMedia.h"

constexpr int DoomMapSurfaces::LIGHT_LEVELS;
constexpr int DoomMapSurfaces::WALL_CONTRAST;
constexpr int DoomSurface::FLOOR;
constexpr int DoomSurface::CEILING;
constexpr int DoomSurface::WALL;
constexpr int DoomSurface::NO_SIDE_PART;

bool DoomMapSurfaces::isSky(const DoomMap &map, const java::String &flat)
{
    return flat.equalsIgnoreCase(map.getSkyBackground().getFlat());
}

bool DoomMapSurfaces::hasTexture(const java::String &name)
{
    return !name.isEmpty() && !name.equals("-");
}

double DoomMapSurfaces::minimum(double a, double b)
{
    return a < b ? a : b;
}

double DoomMapSurfaces::maximum(double a, double b)
{
    return a > b ? a : b;
}

double DoomMapSurfaces::unitsOf(fixed_t height)
{
    return height / static_cast<double>(FixedPointDefs::FRACUNIT);
}

java::ArrayList<int> DoomMapSurfaces::indexes(int count)
{
    java::ArrayList<int> all;
    for (int i = 0; i < count; i++)
    {
        all.add(i);
    }
    return all;
}

DoomMapSurfaces::ColumnRuns::ColumnRuns(const java::String &inName, const DoomPicture &picture)
    : name(inName), columns()
{
    for (int x = 0; x < picture.getWidth(); x++)
    {
        java::ArrayList<int> runs;
        int y = 0;
        while (y < picture.getHeight())
        {
            if (!picture.isOpaque(x, y))
            {
                y++;
                continue;
            }
            const int first = y;
            while (y < picture.getHeight() && picture.isOpaque(x, y))
            {
                y++;
            }
            runs.add(first);
            runs.add(y);
        }
        columns.add(runs);
    }
}

bool DoomMapSurfaces::ColumnRuns::sameRuns(int a, int b) const
{
    const java::ArrayList<int> &first = columns.get(a);
    const java::ArrayList<int> &second = columns.get(b);
    if (first.size() != second.size())
    {
        return false;
    }
    for (int i = 0; i < first.size(); i++)
    {
        if (first.get(i) != second.get(i))
        {
            return false;
        }
    }
    return true;
}

DoomMapSurfaces::SegFrame::SegFrame(const Vector2Dd &inStart, const Vector2Dd &inEnd, double inFirstColumn,
                                    int inLightLevel, bool inScrolling)
    : start(inStart), end(inEnd), firstColumn(inFirstColumn),
      length(std::sqrt((inEnd.x - inStart.x) * (inEnd.x - inStart.x) + (inEnd.y - inStart.y) * (inEnd.y - inStart.y))),
      lightLevel(inLightLevel), scrolling(inScrolling)
{
}

DoomSurface DoomMapSurfaces::SegFrame::quad(const java::String &image, double from, double to, double bottom,
                                            double top, double middle, int sidePart) const
{
    const double a = length > 0.0 ? (from - firstColumn) / length : 0.0;
    const double b = length > 0.0 ? (to - firstColumn) / length : 0.0;
    const Vector2Dd p(start.x + a * (end.x - start.x), start.y + a * (end.y - start.y));
    const Vector2Dd q(start.x + b * (end.x - start.x), start.y + b * (end.y - start.y));
    java::ArrayList<Vector3Dd> vertices;
    vertices.add(Vector3Dd(p.x, p.y, bottom));
    vertices.add(Vector3Dd(q.x, q.y, bottom));
    vertices.add(Vector3Dd(q.x, q.y, top));
    vertices.add(Vector3Dd(p.x, p.y, top));
    java::ArrayList<Vector2Dd> texels;
    texels.add(Vector2Dd(from, middle - bottom));
    texels.add(Vector2Dd(to, middle - bottom));
    texels.add(Vector2Dd(to, middle - top));
    texels.add(Vector2Dd(from, middle - top));
    return DoomSurface(DoomSurface::WALL, image, lightLevel, vertices, texels, scrolling, sidePart);
}

DoomMapSurfaces::DoomMapSurfaces(const DoomMap &map, const DoomMapMedia &media)
    : surfaces()
{
    const DoomMapDynamicState state(map);
    const DoomBspLeafPolygons polygons(map);
    build(map, media, state, polygons, indexes(static_cast<int>(map.getLeaves().size())),
          indexes(static_cast<int>(map.getLineSegments().size())));
}

DoomMapSurfaces::DoomMapSurfaces(const DoomMap &map, const DoomMapMedia &media, const DoomMapDynamicState &state,
                                 const DoomBspLeafPolygons &polygons, const java::ArrayList<int> &subSectors,
                                 const java::ArrayList<int> &segs)
    : surfaces()
{
    build(map, media, state, polygons, subSectors, segs);
}

DoomMapSurfaces::DoomMapSurfaces()
    : surfaces()
{
}

DoomMapSurfaces DoomMapSurfaces::ofLineSide(const DoomMap &map, const DoomMapMedia &media, int line, int side)
{
    DoomMapSurfaces wall;
    const DoomLine &l = map.getLines().get(line);
    const Vector2Di &start = map.getVertices().get(side == 0 ? l.getStartVertex() : l.getEndVertex());
    const Vector2Di &end = map.getVertices().get(side == 0 ? l.getEndVertex() : l.getStartVertex());
    java::ArrayList<ColumnRuns> runs;
    wall.addWall(map, media, DoomMapDynamicState(map), line, side, start, end, 0, runs);
    return wall;
}

DoomMapSurfaces DoomMapSurfaces::ofLineSegment(const DoomMap &map, const DoomMapMedia &media, int segIndex)
{
    DoomMapSurfaces wall;
    java::ArrayList<ColumnRuns> runs;
    wall.addSeg(map, media, DoomMapDynamicState(map), segIndex, runs);
    return wall;
}

DoomMapSurfaces DoomMapSurfaces::ofSector(const DoomMap &map, const DoomMapMedia &media, int sector)
{
    return ofSectorSet(map, media, listOf(sector), true);
}

DoomMapSurfaces DoomMapSurfaces::withoutSector(const DoomMap &map, const DoomMapMedia &media, int sector)
{
    return ofSectorSet(map, media, listOf(sector), false);
}

DoomMapSurfaces DoomMapSurfaces::ofSectors(const DoomMap &map, const DoomMapMedia &media,
                                           const java::ArrayList<int> &sectors)
{
    return ofSectorSet(map, media, sectors, true);
}

DoomMapSurfaces DoomMapSurfaces::withoutSectors(const DoomMap &map, const DoomMapMedia &media,
                                                const java::ArrayList<int> &sectors)
{
    return ofSectorSet(map, media, sectors, false);
}

DoomMapSurfaces DoomMapSurfaces::ofLeaves(const DoomMap &map, const DoomMapMedia &media,
                                          const java::ArrayList<int> &leaves)
{
    return ofLeafSet(map, media, leaves, true);
}

DoomMapSurfaces DoomMapSurfaces::withoutLeaves(const DoomMap &map, const DoomMapMedia &media,
                                               const java::ArrayList<int> &leaves)
{
    return ofLeafSet(map, media, leaves, false);
}

DoomMapSurfaces DoomMapSurfaces::ofLeafSet(const DoomMap &map, const DoomMapMedia &media,
                                           const java::ArrayList<int> &leaves, bool inside)
{
    const int count = static_cast<int>(map.getLeaves().size());
    java::ArrayList<bool> marked;
    for (int i = 0; i < count; i++)
    {
        marked.add(false);
    }
    for (int i = 0; i < static_cast<int>(leaves.size()); i++)
    {
        const int leaf = leaves.get(i);
        if (leaf >= 0 && leaf < count)
        {
            marked.set(leaf, true);
        }
    }
    java::ArrayList<int> subSectors;
    java::ArrayList<int> segs;
    for (int i = 0; i < count; i++)
    {
        if (marked.get(i) != inside)
        {
            continue;
        }
        subSectors.add(i);
        const DoomBspLeaf &leaf = map.getLeaves().get(i);
        for (int k = 0; k < leaf.getLineSegmentCount(); k++)
        {
            segs.add(leaf.getFirstLineSegment() + k);
        }
    }
    const DoomMapDynamicState state(map);
    const DoomBspLeafPolygons polygons(map);
    return DoomMapSurfaces(map, media, state, polygons, subSectors, segs);
}

DoomMapSurfaces DoomMapSurfaces::ofSectorSet(const DoomMap &map, const DoomMapMedia &media,
                                             const java::ArrayList<int> &sectors, bool inside)
{
    const int count = static_cast<int>(map.getSectors().size());
    java::ArrayList<bool> marked;
    for (int i = 0; i < count; i++)
    {
        marked.add(false);
    }
    for (int i = 0; i < static_cast<int>(sectors.size()); i++)
    {
        const int sector = sectors.get(i);
        if (sector >= 0 && sector < count)
        {
            marked.set(sector, true);
        }
    }
    java::ArrayList<int> subSectors;
    for (int i = 0; i < static_cast<int>(map.getLeaves().size()); i++)
    {
        if (isMarked(marked, map.getLeafSector(i)) == inside)
        {
            subSectors.add(i);
        }
    }
    java::ArrayList<int> segs;
    for (int i = 0; i < static_cast<int>(map.getLineSegments().size()); i++)
    {
        if (isMarked(marked, map.getLineSegmentFrontSector(i)) == inside)
        {
            segs.add(i);
        }
    }
    const DoomMapDynamicState state(map);
    const DoomBspLeafPolygons polygons(map);
    return DoomMapSurfaces(map, media, state, polygons, subSectors, segs);
}

bool DoomMapSurfaces::isMarked(const java::ArrayList<bool> &marked, int sector)
{
    return sector >= 0 && sector < static_cast<int>(marked.size()) && marked.get(sector);
}

java::ArrayList<int> DoomMapSurfaces::listOf(int sector)
{
    java::ArrayList<int> sectors;
    sectors.add(sector);
    return sectors;
}

void DoomMapSurfaces::build(const DoomMap &map, const DoomMapMedia &media, const DoomMapDynamicState &state,
                            const DoomBspLeafPolygons &polygons, const java::ArrayList<int> &subSectors,
                            const java::ArrayList<int> &segs)
{
    for (int i = 0; i < subSectors.size(); i++)
    {
        addFlats(map, state, polygons, subSectors.get(i));
    }
    java::ArrayList<ColumnRuns> runs;
    for (int i = 0; i < segs.size(); i++)
    {
        addSeg(map, media, state, segs.get(i), runs);
    }
}

void DoomMapSurfaces::addFlats(const DoomMap &map, const DoomMapDynamicState &state,
                               const DoomBspLeafPolygons &polygons, int subSector)
{
    const java::ArrayList<Vector2Dd> &polygon = polygons.getPolygon(subSector);
    const int sectorIndex = map.getLeafSector(subSector);
    if (polygon.size() < 3 || sectorIndex == DoomMap::NO_SECTOR)
    {
        return;
    }
    const DoomSector &sector = map.getSectors().get(sectorIndex);
    const int light = sector.getLightLevel() & (LIGHT_LEVELS - 1);
    const double floorHeight = unitsOf(state.getFloorZ(sectorIndex));
    const double ceilingHeight = unitsOf(state.getCeilingZ(sectorIndex));
    const java::String &floorFlat = state.getFloorFlat(sectorIndex);
    java::ArrayList<Vector3Dd> floor;
    java::ArrayList<Vector2Dd> floorTexels;
    java::ArrayList<Vector3Dd> ceiling;
    java::ArrayList<Vector2Dd> ceilingTexels;
    for (int j = 0; j < polygon.size(); j++)
    {
        const Vector2Dd &point = polygon.get(j);
        floor.add(Vector3Dd(point.x, point.y, floorHeight));
        floorTexels.add(Vector2Dd(point.x, -point.y));
        // Clockwise seen from above, so that it faces down
        const Vector2Dd &reversed = polygon.get(static_cast<int>(polygon.size()) - 1 - j);
        ceiling.add(Vector3Dd(reversed.x, reversed.y, ceilingHeight));
        ceilingTexels.add(Vector2Dd(reversed.x, -reversed.y));
    }
    if (!isSky(map, floorFlat))
    {
        surfaces.add(DoomSurface(DoomSurface::FLOOR, floorFlat, light, floor, floorTexels));
    }
    if (!isSky(map, sector.getCeilingFlat()))
    {
        surfaces.add(DoomSurface(DoomSurface::CEILING, sector.getCeilingFlat(), light, ceiling, ceilingTexels));
    }
}

void DoomMapSurfaces::addSeg(const DoomMap &map, const DoomMapMedia &media, const DoomMapDynamicState &state,
                             int segIndex, java::ArrayList<ColumnRuns> &runs)
{
    const DoomBspLineSegment &seg = map.getLineSegments().get(segIndex);
    addWall(map, media, state, seg.getLine(), seg.getSide(), map.getVertices().get(seg.getStartVertex()),
            map.getVertices().get(seg.getEndVertex()), seg.getOffset(), runs);
}

/**
The parts of the wall of a side of a line from start to end, which is offset map units after the start of the side
*/
void DoomMapSurfaces::addWall(const DoomMap &map, const DoomMapMedia &media, const DoomMapDynamicState &state,
                              int lineIndex, int sideOfLine, const Vector2Di &start, const Vector2Di &end, int offset,
                              java::ArrayList<ColumnRuns> &runs)
{
    const int frontIndex = map.getLineSector(lineIndex, sideOfLine);
    if (frontIndex == DoomMap::NO_SECTOR)
    {
        return;
    }
    const DoomLine &line = map.getLines().get(lineIndex);
    const int sideIndex = line.getSide(sideOfLine);
    const DoomLineSide &side = map.getLineSides().get(sideIndex);
    const java::String &upperTexture = state.getTexture(sideIndex, DoomMapDynamicState::UPPER);
    const java::String &middleTexture = state.getTexture(sideIndex, DoomMapDynamicState::MIDDLE);
    const java::String &lowerTexture = state.getTexture(sideIndex, DoomMapDynamicState::LOWER);
    const DoomSector &front = map.getSectors().get(frontIndex);
    int light = front.getLightLevel() & (LIGHT_LEVELS - 1);
    if (start.x() == end.x())
    {
        light += WALL_CONTRAST;
    }
    else if (start.y() == end.y())
    {
        light -= WALL_CONTRAST;
    }
    light = light < 0 ? 0 : (light >= LIGHT_LEVELS ? LIGHT_LEVELS - 1 : light);
    const SegFrame frame(Vector2Dd(start.x(), start.y()), Vector2Dd(end.x(), end.y()),
                         side.getTextureOffset().x() + offset, light,
                         sideOfLine == 0 && DoomLineSpecialUtil::isSpecial(DoomLineSpecial::SCROLL_FRONT_SIDE,
                                                                           state.getLineSpecial(lineIndex)));
    const double rowOffset = side.getTextureOffset().y();
    const double frontFloor = unitsOf(state.getFloorZ(frontIndex));
    const double frontTop = unitsOf(state.getCeilingZ(frontIndex));
    double frontCeiling = frontTop;
    const int backIndex = map.getLineSector(lineIndex, sideOfLine ^ 1);
    if (backIndex == DoomMap::NO_SECTOR)
    {
        const int height = media.getTexture(middleTexture).getHeight();
        const double middle =
            line.hasFlag(DoomLineFlag::LOWER_TEXTURE_UNPEGGED) ? frontFloor + height : frontCeiling;
        addPart(frame, middleTexture, frontFloor, frontCeiling, middle + rowOffset, DoomMapDynamicState::MIDDLE);
        return;
    }
    const DoomSector &back = map.getSectors().get(backIndex);
    const double backFloor = unitsOf(state.getFloorZ(backIndex));
    const double backCeiling = unitsOf(state.getCeilingZ(backIndex));
    // Between two skies, the wall above the lower ceiling is not drawn
    if (isSky(map, front.getCeilingFlat()) && isSky(map, back.getCeilingFlat()))
    {
        frontCeiling = backCeiling;
    }
    if (backCeiling < frontCeiling)
    {
        const int height = media.getTexture(upperTexture).getHeight();
        const double middle =
            line.hasFlag(DoomLineFlag::UPPER_TEXTURE_UNPEGGED) ? frontCeiling : backCeiling + height;
        addPart(frame, upperTexture, backCeiling, frontCeiling, middle + rowOffset, DoomMapDynamicState::UPPER);
    }
    if (backFloor > frontFloor)
    {
        const double middle = line.hasFlag(DoomLineFlag::LOWER_TEXTURE_UNPEGGED) ? frontCeiling : backFloor;
        addPart(frame, lowerTexture, frontFloor, backFloor, middle + rowOffset, DoomMapDynamicState::LOWER);
    }
    if (hasTexture(middleTexture))
    {
        const ColumnRuns &columns = runsOf(runs, media, middleTexture);
        const int height = media.getTexture(middleTexture).getHeight();
        const double low = maximum(frontFloor, backFloor);
        const double high = minimum(frontTop, backCeiling);
        const double middle = line.hasFlag(DoomLineFlag::LOWER_TEXTURE_UNPEGGED) ? low + height : high;
        addMaskedPart(frame, columns, low, high, middle + rowOffset, height);
    }
}

/**
A part of a wall that repeats its texture, empty when it is missing
*/
void DoomMapSurfaces::addPart(const SegFrame &frame, const java::String &texture, double bottom, double top,
                              double middle, int sidePart)
{
    if (top <= bottom)
    {
        return;
    }
    const java::String image = hasTexture(texture) ? texture : java::String();
    surfaces.add(frame.quad(image, frame.getFirstColumn(), frame.getFirstColumn() + frame.getLength(), bottom, top,
                            middle, sidePart));
}

/**
The opaque texels of a texture shown once between the heights middle - height and middle, cut to bottom and top
*/
void DoomMapSurfaces::addMaskedPart(const SegFrame &frame, const ColumnRuns &runs, double bottom, double top,
                                    double middle, int height)
{
    const int width = runs.getWidth();
    const double first = frame.getFirstColumn();
    const double last = first + frame.getLength();
    if (width == 0 || top <= bottom || height <= 0 || last <= first)
    {
        return;
    }
    double from = first;
    while (from < last)
    {
        // The columns from "from" up to "to" with the same runs as the column of "from"
        const int column = ((static_cast<int>(std::floor(from)) % width) + width) % width;
        double to = minimum(std::floor(from) + 1.0, last);
        while (to < last && runs.sameRuns(column, ((static_cast<int>(std::floor(to)) % width) + width) % width))
        {
            to = minimum(to + 1.0, last);
        }
        const java::ArrayList<int> &columnRuns = runs.getRuns(column);
        for (int r = 0; r + 1 < columnRuns.size(); r += 2)
        {
            const double runTop = minimum(middle - columnRuns.get(r), top);
            const double runBottom = maximum(middle - columnRuns.get(r + 1), bottom);
            if (runBottom < runTop)
            {
                surfaces.add(frame.quad(runs.getName(), from, to, runBottom, runTop, middle,
                                        DoomMapDynamicState::MIDDLE));
            }
        }
        from = to;
    }
}

const DoomMapSurfaces::ColumnRuns &DoomMapSurfaces::runsOf(java::ArrayList<ColumnRuns> &runs,
                                                           const DoomMapMedia &media, const java::String &texture)
{
    for (int i = 0; i < runs.size(); i++)
    {
        if (runs.get(i).getName().equalsIgnoreCase(texture))
        {
            return runs.get(i);
        }
    }
    runs.add(ColumnRuns(texture, media.getTexture(texture)));
    return runs.get(static_cast<int>(runs.size()) - 1);
}
