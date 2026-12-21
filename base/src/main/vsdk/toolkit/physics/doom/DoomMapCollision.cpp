#include <climits>
#include <cstdlib>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/numericalAnalysis/fixedPointArithmetic/FixedPoint.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMap.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapDynamicState.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomPlanarGeometry.h"
#include "vsdk/toolkit/numericalAnalysis/lookUpTables/LookUpTableTrigonometric.h"
#include "vsdk/toolkit/physics/doom/DoomMapCollision.h"

constexpr fixed_t DoomMapCollision::MAXIMUM_STEP;
constexpr int DoomWall::NO_SECTOR;

int DoomMapCollision::sectorOfSide(const DoomMap &map, int side)
{
    if (side == DoomLineSideIndexUtil::getIndex(DoomLineSideIndex::NO_SIDE) || side < 0 ||
        side >= map.getLineSides().size())
    {
        return DoomWall::NO_SECTOR;
    }
    return map.getLineSides().get(side).getSector();
}

bool DoomMapCollision::touches(const DoomWall &wall, const Bounds2Di &box)
{
    const Bounds2Di &wallBox = wall.getBox();
    if (box.getMaximum().x() <= wallBox.getMinimum().x() || box.getMinimum().x() >= wallBox.getMaximum().x() ||
        box.getMaximum().y() <= wallBox.getMinimum().y() || box.getMinimum().y() >= wallBox.getMaximum().y())
    {
        return false;
    }
    const DoomDirectedLine &line = wall.getLine();
    return DoomPlanarGeometry::boxOnLineSide(box, line.getX(), line.getY(), line.getDirectionX(), line.getDirectionY(),
                                             wall.getSlope()) == -1;
}

DoomMapCollision::DoomMapCollision(const DoomMap &map, const DoomMapDynamicState &inState,
                                   bool inThroughTwoSidedWalls)
    : state(inState), throughTwoSidedWalls(inThroughTwoSidedWalls), walls(), subSectorSectors(), nodes(map.getNodes()),
      blockMap(map.getLineBlockGrid())
{
    const java::ArrayList<Vector2Di> &vertices = map.getVertices();
    for (long int i = 0; i < map.getLines().size(); i++)
    {
        const DoomLine &lineDef = map.getLines().get(i);
        const Vector2Di &start = vertices.get(lineDef.getStartVertex());
        const Vector2Di &end = vertices.get(lineDef.getEndVertex());
        const fixed_t x1 = start.x() << FixedPointDefs::FRACBITS;
        const fixed_t y1 = start.y() << FixedPointDefs::FRACBITS;
        const fixed_t x2 = end.x() << FixedPointDefs::FRACBITS;
        const fixed_t y2 = end.y() << FixedPointDefs::FRACBITS;
        const Bounds2Di box(Vector2Di(x1 < x2 ? x1 : x2, y1 < y2 ? y1 : y2),
                            Vector2Di(x1 < x2 ? x2 : x1, y1 < y2 ? y2 : y1));
        walls.add(DoomWall(DoomDirectedLine(x1, y1, x2 - x1, y2 - y1), box,
                           DoomPlanarGeometry::slopeOf(x2 - x1, y2 - y1), lineDef.getFlags(),
                           sectorOfSide(map, lineDef.getFrontSide()), sectorOfSide(map, lineDef.getBackSide())));
    }
    for (long int i = 0; i < map.getLeaves().size(); i++)
    {
        subSectorSectors.add(map.getLeafSector(static_cast<int>(i)));
    }
}

fixed_t DoomMapCollision::getFloorZ(int sector) const
{
    return state.getFloorZ(sector);
}

fixed_t DoomMapCollision::getCeilingZ(int sector) const
{
    return state.getCeilingZ(sector);
}

fixed_t DoomMapCollision::blockOriginX() const
{
    return blockMap.getOrigin().x() << FixedPointDefs::FRACBITS;
}

fixed_t DoomMapCollision::blockOriginY() const
{
    return blockMap.getOrigin().y() << FixedPointDefs::FRACBITS;
}

bool DoomMapCollision::hasBlock(int column, int row) const
{
    return blockMap.hasHeader() && column >= 0 && row >= 0 && column < blockMap.getColumns() &&
           row < blockMap.getRows();
}

int DoomMapCollision::sectorAt(fixed_t x, fixed_t y) const
{
    int child = 0;
    if (nodes.size() == 0)
    {
        child = DoomBspNode::LEAF_FLAG;
    }
    else
    {
        child = static_cast<int>(nodes.size() - 1);
    }
    while (!DoomBspNode::isLeaf(child))
    {
        const DoomBspNode &node = nodes.get(child);
        const int side =
            DoomPlanarGeometry::pointOnSide(x, y, node.getPartitionOrigin().x() << FixedPointDefs::FRACBITS,
                                            node.getPartitionOrigin().y() << FixedPointDefs::FRACBITS,
                                            node.getPartitionDirection().x() << FixedPointDefs::FRACBITS,
                                            node.getPartitionDirection().y() << FixedPointDefs::FRACBITS);
        child = node.getChild(side);
    }
    const int subSector = DoomBspNode::indexOf(child);
    if (subSector >= subSectorSectors.size())
    {
        return DoomWall::NO_SECTOR;
    }
    return subSectorSectors.get(subSector);
}

void DoomMapCollision::opening(const DoomWall &wall, fixed_t &top, fixed_t &bottom, fixed_t &lowFloor) const
{
    const int front = wall.getFrontSector();
    const int back = wall.getBackSector();
    top = state.getCeilingZ(front) < state.getCeilingZ(back) ? state.getCeilingZ(front) : state.getCeilingZ(back);
    if (state.getFloorZ(front) > state.getFloorZ(back))
    {
        bottom = state.getFloorZ(front);
        lowFloor = state.getFloorZ(back);
    }
    else
    {
        bottom = state.getFloorZ(back);
        lowFloor = state.getFloorZ(front);
    }
}

bool DoomMapCollision::checkWall(const DoomWall &wall, const Bounds2Di &box, fixed_t &floorZ, fixed_t &ceilingZ,
                                 fixed_t &dropOffZ) const
{
    const Bounds2Di &wallBox = wall.getBox();
    if (box.getMaximum().x() <= wallBox.getMinimum().x() || box.getMinimum().x() >= wallBox.getMaximum().x() ||
        box.getMaximum().y() <= wallBox.getMinimum().y() || box.getMinimum().y() >= wallBox.getMaximum().y())
    {
        return true;
    }
    const DoomDirectedLine &line = wall.getLine();
    if (DoomPlanarGeometry::boxOnLineSide(box, line.getX(), line.getY(), line.getDirectionX(), line.getDirectionY(),
                                          wall.getSlope()) != -1)
    {
        return true;
    }
    // A one sided line, or a line that blocks everything
    if (wall.getBackSector() == DoomWall::NO_SECTOR || wall.getFrontSector() == DoomWall::NO_SECTOR)
    {
        return false;
    }
    if (throughTwoSidedWalls)
    {
        return true; // a wall with a sector behind it neither stops nor clips, even when it blocks
    }
    if (DoomLineFlagUtil::isIn(DoomLineFlag::BLOCKS, wall.getFlags()))
    {
        return false;
    }
    fixed_t top;
    fixed_t bottom;
    fixed_t lowFloor;
    opening(wall, top, bottom, lowFloor);
    if (top < ceilingZ)
    {
        ceilingZ = top;
    }
    if (bottom > floorZ)
    {
        floorZ = bottom;
    }
    if (lowFloor < dropOffZ)
    {
        dropOffZ = lowFloor;
    }
    return true;
}

DoomPlacement DoomMapCollision::checkPosition(fixed_t x, fixed_t y, fixed_t radius) const
{
    return place(x, y, radius, nullptr);
}

DoomPlacement DoomMapCollision::place(fixed_t x, fixed_t y, fixed_t radius, java::ArrayList<int> *touched) const
{
    const Bounds2Di box(Vector2Di(x - radius, y - radius), Vector2Di(x + radius, y + radius));
    const int sector = sectorAt(x, y);
    fixed_t floorZ = sector == DoomWall::NO_SECTOR ? 0 : state.getFloorZ(sector);
    fixed_t ceilingZ = sector == DoomWall::NO_SECTOR ? 0 : state.getCeilingZ(sector);
    fixed_t dropOffZ = floorZ;
    if (!blockMap.hasHeader())
    {
        for (long int i = 0; i < walls.size(); i++)
        {
            if (!checkWall(walls.get(i), box, floorZ, ceilingZ, dropOffZ))
            {
                return DoomPlacement(false, floorZ, ceilingZ, dropOffZ);
            }
            if (touched != nullptr && touches(walls.get(i), box))
            {
                touched->add(static_cast<int>(i));
            }
        }
        return DoomPlacement(true, floorZ, ceilingZ, dropOffZ);
    }
    const int left = (box.getMinimum().x() - blockOriginX()) >> MAP_BLOCK_SHIFT;
    const int right = (box.getMaximum().x() - blockOriginX()) >> MAP_BLOCK_SHIFT;
    const int bottom = (box.getMinimum().y() - blockOriginY()) >> MAP_BLOCK_SHIFT;
    const int top = (box.getMaximum().y() - blockOriginY()) >> MAP_BLOCK_SHIFT;
    const java::ArrayList<short> &words = blockMap.getWords();
    for (int column = left; column <= right; column++)
    {
        for (int row = bottom; row <= top; row++)
        {
            if (!hasBlock(column, row))
            {
                continue;
            }
            // As the engine, the list starts with the line 0
            for (long int k = blockMap.getListOffset(column, row);
                 k < words.size() && words.get(k) != DoomLineBlockGrid::LIST_END; k++)
            {
                const int wall = static_cast<unsigned short>(words.get(k));
                if (wall >= walls.size())
                {
                    continue;
                }
                if (!checkWall(walls.get(wall), box, floorZ, ceilingZ, dropOffZ))
                {
                    return DoomPlacement(false, floorZ, ceilingZ, dropOffZ);
                }
                if (touched != nullptr && touches(walls.get(wall), box))
                {
                    touched->add(wall);
                }
            }
        }
    }
    return DoomPlacement(true, floorZ, ceilingZ, dropOffZ);
}

bool DoomMapCollision::tryMove(DoomBody &body, fixed_t x, fixed_t y, DoomWallCrossings *crossings) const
{
    java::ArrayList<int> touched;
    const DoomPlacement placement = place(x, y, body.getRadius(), crossings == nullptr ? nullptr : &touched);
    if (!placement.isFree())
    {
        return false;
    }
    fixed_t ceilingZ = placement.getCeilingZ();
    if (throughTwoSidedWalls)
    {
        // Any step and any opening: the body stands on the floor of the sector, with room under its ceiling
        if (ceilingZ < placement.getFloorZ() + body.getHeight())
        {
            ceilingZ = placement.getFloorZ() + body.getHeight();
        }
    }
    else if (placement.getCeilingZ() - placement.getFloorZ() < body.getHeight())
    {
        return false; // it does not fit
    }
    else if (placement.getCeilingZ() - body.getZ() < body.getHeight())
    {
        return false; // it must lower itself to fit
    }
    else if (placement.getFloorZ() - body.getZ() > MAXIMUM_STEP)
    {
        return false; // too big a step up
    }
    // The player may go down any drop
    const fixed_t oldX = body.getX();
    const fixed_t oldY = body.getY();
    body.moveTo(x, y, placement.getFloorZ(), ceilingZ);

    // The walls crossed, from the last one touched
    for (long int i = touched.size() - 1; i >= 0; i--)
    {
        const DoomDirectedLine &line = walls.get(touched.get(i)).getLine();
        const int side = DoomPlanarGeometry::pointOnLineSide(body.getX(), body.getY(), line.getX(), line.getY(),
                                                             line.getDirectionX(), line.getDirectionY());
        const int oldSide = DoomPlanarGeometry::pointOnLineSide(oldX, oldY, line.getX(), line.getY(),
                                                                line.getDirectionX(), line.getDirectionY());
        if (side != oldSide)
        {
            crossings->crossWall(touched.get(i), oldSide);
        }
    }
    return true;
}

bool DoomMapCollision::clipHeight(DoomBody &body) const
{
    const bool onFloor = body.getZ() == body.getFloorZ();
    const DoomPlacement placement = checkPosition(body.getX(), body.getY(), body.getRadius());
    body.moveTo(body.getX(), body.getY(), placement.getFloorZ(), placement.getCeilingZ());
    if (onFloor)
    {
        body.setZ(body.getFloorZ());
    }
    else if (body.getZ() + body.getHeight() > body.getCeilingZ())
    {
        body.setZ(body.getCeilingZ() - body.getHeight());
    }
    return body.getCeilingZ() - body.getFloorZ() >= body.getHeight();
}

fixed_t DoomMapCollision::getOpeningHeight(int wall) const
{
    const DoomWall &line = walls.get(wall);
    if (line.getBackSector() == DoomWall::NO_SECTOR || line.getFrontSector() == DoomWall::NO_SECTOR)
    {
        return 0;
    }
    fixed_t top;
    fixed_t bottom;
    fixed_t lowFloor;
    opening(line, top, bottom, lowFloor);
    return top - bottom;
}

bool DoomMapCollision::stopsSlide(const DoomBody &body, const DoomWall &wall) const
{
    if (!DoomLineFlagUtil::isIn(DoomLineFlag::TWO_SIDED, wall.getFlags()))
    {
        const DoomDirectedLine &line = wall.getLine();
        // The body slides along the back of a one sided line
        return DoomPlanarGeometry::pointOnLineSide(body.getX(), body.getY(), line.getX(), line.getY(),
                                                   line.getDirectionX(), line.getDirectionY()) == 0;
    }
    if (wall.getBackSector() == DoomWall::NO_SECTOR || wall.getFrontSector() == DoomWall::NO_SECTOR)
    {
        return true; // no opening
    }
    if (throughTwoSidedWalls)
    {
        return false;
    }
    fixed_t top;
    fixed_t bottom;
    fixed_t lowFloor;
    opening(wall, top, bottom, lowFloor);
    return top - bottom < body.getHeight() || top - body.getZ() < body.getHeight() ||
           bottom - body.getZ() > MAXIMUM_STEP;
}

void DoomMapCollision::intercepts(fixed_t x1, fixed_t y1, fixed_t x2, fixed_t y2, java::ArrayList<fixed_t> &fractions,
                                  java::ArrayList<int> &crossed) const
{
    // Do not start exactly on a line of the block map
    if (((x1 - blockOriginX()) & (MAP_BLOCK_SIZE - 1)) == 0)
    {
        x1 += FixedPointDefs::FRACUNIT;
    }
    if (((y1 - blockOriginY()) & (MAP_BLOCK_SIZE - 1)) == 0)
    {
        y1 += FixedPointDefs::FRACUNIT;
    }
    const DoomDirectedLine trace(x1, y1, x2 - x1, y2 - y1);
    java::ArrayList<bool> visited;
    for (long int i = 0; i < walls.size(); i++)
    {
        visited.add(false);
    }
    // The walls that the trace crosses, block by block (P_PathTraverse)
    x1 -= blockOriginX();
    y1 -= blockOriginY();
    x2 -= blockOriginX();
    y2 -= blockOriginY();
    const int blockX1 = x1 >> MAP_BLOCK_SHIFT;
    const int blockY1 = y1 >> MAP_BLOCK_SHIFT;
    const int blockX2 = x2 >> MAP_BLOCK_SHIFT;
    const int blockY2 = y2 >> MAP_BLOCK_SHIFT;
    int stepX;
    int stepY;
    fixed_t partial;
    fixed_t deltaX;
    fixed_t deltaY;
    if (blockX2 > blockX1)
    {
        stepX = 1;
        partial = FixedPointDefs::FRACUNIT - ((x1 >> MAP_BLOCK_TO_FRACTION) & (FixedPointDefs::FRACUNIT - 1));
        deltaY = FixedPoint::fixedDiv(y2 - y1, abs(x2 - x1));
    }
    else if (blockX2 < blockX1)
    {
        stepX = -1;
        partial = (x1 >> MAP_BLOCK_TO_FRACTION) & (FixedPointDefs::FRACUNIT - 1);
        deltaY = FixedPoint::fixedDiv(y2 - y1, abs(x2 - x1));
    }
    else
    {
        stepX = 0;
        partial = FixedPointDefs::FRACUNIT;
        deltaY = 256 * FixedPointDefs::FRACUNIT;
    }
    fixed_t interceptY = (y1 >> MAP_BLOCK_TO_FRACTION) + FixedPoint::fixedMul(partial, deltaY);
    if (blockY2 > blockY1)
    {
        stepY = 1;
        partial = FixedPointDefs::FRACUNIT - ((y1 >> MAP_BLOCK_TO_FRACTION) & (FixedPointDefs::FRACUNIT - 1));
        deltaX = FixedPoint::fixedDiv(x2 - x1, abs(y2 - y1));
    }
    else if (blockY2 < blockY1)
    {
        stepY = -1;
        partial = (y1 >> MAP_BLOCK_TO_FRACTION) & (FixedPointDefs::FRACUNIT - 1);
        deltaX = FixedPoint::fixedDiv(x2 - x1, abs(y2 - y1));
    }
    else
    {
        stepY = 0;
        partial = FixedPointDefs::FRACUNIT;
        deltaX = 256 * FixedPointDefs::FRACUNIT;
    }
    fixed_t interceptX = (x1 >> MAP_BLOCK_TO_FRACTION) + FixedPoint::fixedMul(partial, deltaX);
    int column = blockX1;
    int row = blockY1;
    const java::ArrayList<short> &words = blockMap.getWords();
    for (int count = 0; count < MAXIMUM_TRACE_BLOCKS; count++)
    {
        if (hasBlock(column, row))
        {
            for (long int k = blockMap.getListOffset(column, row);
                 k < words.size() && words.get(k) != DoomLineBlockGrid::LIST_END; k++)
            {
                const int index = static_cast<unsigned short>(words.get(k));
                if (index >= walls.size() || visited.get(index))
                {
                    continue;
                }
                visited.set(index, true);
                const DoomDirectedLine &line = walls.get(index).getLine();
                int side1;
                int side2;
                const fixed_t endX = line.getX() + line.getDirectionX();
                const fixed_t endY = line.getY() + line.getDirectionY();
                const fixed_t traceEndX = trace.getX() + trace.getDirectionX();
                const fixed_t traceEndY = trace.getY() + trace.getDirectionY();
                if (trace.getDirectionX() > FixedPointDefs::FRACUNIT * 16 || trace.getDirectionY() > FixedPointDefs::FRACUNIT * 16 ||
                    trace.getDirectionX() < -FixedPointDefs::FRACUNIT * 16 || trace.getDirectionY() < -FixedPointDefs::FRACUNIT * 16)
                {
                    side1 = DoomPlanarGeometry::pointOnDivlineSide(line.getX(), line.getY(), &trace);
                    side2 = DoomPlanarGeometry::pointOnDivlineSide(endX, endY, &trace);
                }
                else
                {
                    side1 = DoomPlanarGeometry::pointOnLineSide(trace.getX(), trace.getY(), line.getX(), line.getY(),
                                                                line.getDirectionX(), line.getDirectionY());
                    side2 = DoomPlanarGeometry::pointOnLineSide(traceEndX, traceEndY, line.getX(), line.getY(),
                                                                line.getDirectionX(), line.getDirectionY());
                }
                if (side1 == side2)
                {
                    continue; // the line is not crossed
                }
                const fixed_t fraction = DoomPlanarGeometry::interceptVector(&trace, &line);
                if (fraction < 0)
                {
                    continue; // behind the start
                }
                fractions.add(fraction);
                crossed.add(index);
            }
        }
        if (column == blockX2 && row == blockY2)
        {
            break;
        }
        if ((interceptY >> FixedPointDefs::FRACBITS) == row)
        {
            interceptY += deltaY;
            column += stepX;
        }
        else if ((interceptX >> FixedPointDefs::FRACBITS) == column)
        {
            interceptX += deltaX;
            row += stepY;
        }
    }
}

java::ArrayList<int> DoomMapCollision::wallsAlong(fixed_t x1, fixed_t y1, fixed_t x2, fixed_t y2) const
{
    java::ArrayList<fixed_t> fractions;
    java::ArrayList<int> crossed;
    intercepts(x1, y1, x2, y2, fractions, crossed);
    java::ArrayList<int> along;
    for (long int count = fractions.size(); count > 0; count--)
    {
        fixed_t distance = INT_MAX;
        long int nearest = 0;
        for (long int i = 0; i < fractions.size(); i++)
        {
            if (fractions.get(i) < distance)
            {
                distance = fractions.get(i);
                nearest = i;
            }
        }
        if (distance > FixedPointDefs::FRACUNIT)
        {
            break;
        }
        along.add(crossed.get(nearest));
        fractions.set(nearest, INT_MAX);
    }
    return along;
}

void DoomMapCollision::traceSlide(const DoomBody &body, fixed_t x1, fixed_t y1, fixed_t x2, fixed_t y2,
                                  fixed_t &bestFraction, int &bestWall) const
{
    java::ArrayList<fixed_t> fractions;
    java::ArrayList<int> crossed;
    intercepts(x1, y1, x2, y2, fractions, crossed);

    // The crossed walls from the nearest one, up to the first that stops the
    // body (P_TraverseIntercepts)
    for (long int count = fractions.size(); count > 0; count--)
    {
        fixed_t distance = INT_MAX;
        long int nearest = 0;
        for (long int i = 0; i < fractions.size(); i++)
        {
            if (fractions.get(i) < distance)
            {
                distance = fractions.get(i);
                nearest = i;
            }
        }
        if (distance > FixedPointDefs::FRACUNIT)
        {
            return;
        }
        if (stopsSlide(body, walls.get(crossed.get(nearest))))
        {
            if (distance < bestFraction)
            {
                bestFraction = distance;
                bestWall = crossed.get(nearest);
            }
            return;
        }
        fractions.set(nearest, INT_MAX);
    }
}

void DoomMapCollision::slideAlong(const DoomBody &body, const DoomWall &wall, fixed_t &moveX, fixed_t &moveY) const
{
    if (wall.getSlope() == DoomPlanarGeometry::HORIZONTAL)
    {
        moveY = 0;
        return;
    }
    if (wall.getSlope() == DoomPlanarGeometry::VERTICAL)
    {
        moveX = 0;
        return;
    }
    const DoomDirectedLine &line = wall.getLine();
    const int side = DoomPlanarGeometry::pointOnLineSide(body.getX(), body.getY(), line.getX(), line.getY(),
                                                         line.getDirectionX(), line.getDirectionY());
    angle_t lineAngle = DoomPlanarGeometry::pointToAngle(0, 0, line.getDirectionX(), line.getDirectionY());
    if (side == 1)
    {
        lineAngle += LookUpTableTrigonometricDefs::ANG180;
    }
    const angle_t moveAngle = DoomPlanarGeometry::pointToAngle(0, 0, moveX, moveY);
    angle_t deltaAngle = moveAngle - lineAngle;
    if (deltaAngle > LookUpTableTrigonometricDefs::ANG180)
    {
        deltaAngle += LookUpTableTrigonometricDefs::ANG180;
    }
    lineAngle >>= LookUpTableTrigonometricDefs::ANGLETOFINESHIFT;
    deltaAngle >>= LookUpTableTrigonometricDefs::ANGLETOFINESHIFT;
    const fixed_t moveLength = DoomPlanarGeometry::aproxDistance(moveX, moveY);
    const fixed_t newLength = FixedPoint::fixedMul(moveLength, LookUpTableTrigonometric::getFinecosine()[deltaAngle]);
    moveX = FixedPoint::fixedMul(newLength, LookUpTableTrigonometric::getFinecosine()[lineAngle]);
    moveY = FixedPoint::fixedMul(newLength, LookUpTableTrigonometric::finesine[lineAngle]);
}

void DoomMapCollision::stairStep(DoomBody &body, DoomWallCrossings *crossings) const
{
    if (!tryMove(body, body.getX(), body.getY() + body.getMomentumY(), crossings))
    {
        tryMove(body, body.getX() + body.getMomentumX(), body.getY(), crossings);
    }
}

void DoomMapCollision::slideMove(DoomBody &body, DoomWallCrossings *crossings) const
{
    // Three tries at most, then the moves along the axes
    for (int hitCount = 1; hitCount < 3; hitCount++)
    {
        const fixed_t radius = body.getRadius();
        const fixed_t leadX = body.getMomentumX() > 0 ? body.getX() + radius : body.getX() - radius;
        const fixed_t trailX = body.getMomentumX() > 0 ? body.getX() - radius : body.getX() + radius;
        const fixed_t leadY = body.getMomentumY() > 0 ? body.getY() + radius : body.getY() - radius;
        const fixed_t trailY = body.getMomentumY() > 0 ? body.getY() - radius : body.getY() + radius;
        const fixed_t momentumX = body.getMomentumX();
        const fixed_t momentumY = body.getMomentumY();

        // The corners of the box that go ahead
        fixed_t bestFraction = FixedPointDefs::FRACUNIT + 1;
        int bestWall = 0;
        traceSlide(body, leadX, leadY, leadX + momentumX, leadY + momentumY, bestFraction, bestWall);
        traceSlide(body, trailX, leadY, trailX + momentumX, leadY + momentumY, bestFraction, bestWall);
        traceSlide(body, leadX, trailY, leadX + momentumX, trailY + momentumY, bestFraction, bestWall);
        if (bestFraction == FixedPointDefs::FRACUNIT + 1)
        {
            stairStep(body, crossings);
            return;
        }

        // Up to the wall, keeping away from it
        bestFraction -= SLIDE_MARGIN;
        if (bestFraction > 0)
        {
            const fixed_t newX = FixedPoint::fixedMul(momentumX, bestFraction);
            const fixed_t newY = FixedPoint::fixedMul(momentumY, bestFraction);
            if (!tryMove(body, body.getX() + newX, body.getY() + newY, crossings))
            {
                stairStep(body, crossings);
                return;
            }
        }

        // The rest of the move, along the wall
        bestFraction = FixedPointDefs::FRACUNIT - (bestFraction + SLIDE_MARGIN);
        if (bestFraction > FixedPointDefs::FRACUNIT)
        {
            bestFraction = FixedPointDefs::FRACUNIT;
        }
        if (bestFraction <= 0)
        {
            return;
        }
        fixed_t moveX = FixedPoint::fixedMul(momentumX, bestFraction);
        fixed_t moveY = FixedPoint::fixedMul(momentumY, bestFraction);
        slideAlong(body, walls.get(bestWall), moveX, moveY);
        body.setMomentum(moveX, moveY);
        if (tryMove(body, body.getX() + moveX, body.getY() + moveY, crossings))
        {
            return;
        }
    }
    stairStep(body, crossings);
}
