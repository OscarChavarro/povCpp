#include <cstdlib>

#include "vsdk/toolkit/numericalAnalysis/fixedPointArithmetic/FixedPoint.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomPlanarGeometry.h"
#include "vsdk/toolkit/numericalAnalysis/lookUpTables/LookUpTableTrigonometric.h"

constexpr int DoomPlanarGeometry::HORIZONTAL;
constexpr int DoomPlanarGeometry::VERTICAL;
constexpr int DoomPlanarGeometry::POSITIVE;
constexpr int DoomPlanarGeometry::NEGATIVE;

/**
To get a global angle from cartesian coordinates, the coordinates are
flipped until they are in the first octant of the coordinate system, then
the y (<=x) is scaled and divided by x to get a tangent (slope) value which
is looked up in the tantoangle[] table.
*/
angle_t DoomPlanarGeometry::pointToAngle(fixed_t x1, fixed_t y1, fixed_t x2, fixed_t y2)
{
    fixed_t x = x2 - x1;
    fixed_t y = y2 - y1;

    if ((!x) && (!y))
        return 0;

    if (x >= 0)
    {
        // x >=0
        if (y >= 0)
        {
            // y>= 0

            if (x > y)
            {
                // octant 0
                return LookUpTableTrigonometric::tantoangle[LookUpTableTrigonometric::slopeDiv(y, x)];
            }
            else
            {
                // octant 1
                return LookUpTableTrigonometricDefs::ANG90 - 1 - LookUpTableTrigonometric::tantoangle[LookUpTableTrigonometric::slopeDiv(x, y)];
            }
        }
        else
        {
            // y<0
            y = -y;

            if (x > y)
            {
                // octant 8
                return -LookUpTableTrigonometric::tantoangle[LookUpTableTrigonometric::slopeDiv(y, x)];
            }
            else
            {
                // octant 7
                return LookUpTableTrigonometricDefs::ANG270 + LookUpTableTrigonometric::tantoangle[LookUpTableTrigonometric::slopeDiv(x, y)];
            }
        }
    }
    else
    {
        // x<0
        x = -x;

        if (y >= 0)
        {
            // y>= 0
            if (x > y)
            {
                // octant 3
                return LookUpTableTrigonometricDefs::ANG180 - 1 - LookUpTableTrigonometric::tantoangle[LookUpTableTrigonometric::slopeDiv(y, x)];
            }
            else
            {
                // octant 2
                return LookUpTableTrigonometricDefs::ANG90 + LookUpTableTrigonometric::tantoangle[LookUpTableTrigonometric::slopeDiv(x, y)];
            }
        }
        else
        {
            // y<0
            y = -y;

            if (x > y)
            {
                // octant 4
                return LookUpTableTrigonometricDefs::ANG180 + LookUpTableTrigonometric::tantoangle[LookUpTableTrigonometric::slopeDiv(y, x)];
            }
            else
            {
                // octant 5
                return LookUpTableTrigonometricDefs::ANG270 - 1 - LookUpTableTrigonometric::tantoangle[LookUpTableTrigonometric::slopeDiv(x, y)];
            }
        }
    }
    return 0;
}

fixed_t DoomPlanarGeometry::pointToDist(fixed_t x1, fixed_t y1, fixed_t x2, fixed_t y2)
{
    int angle;
    fixed_t dx;
    fixed_t dy;
    fixed_t temp;
    fixed_t dist;
    fixed_t frac;

    dx = abs(x2 - x1);
    dy = abs(y2 - y1);

    if (dy > dx)
    {
        temp = dx;
        dx = dy;
        dy = temp;
    }

    // both points are the same one: crashes in udm1.wad
    if (dx != 0)
    {
        frac = FixedPoint::fixedDiv(dy, dx);
    }
    else
    {
        frac = 0;
    }

    angle = (LookUpTableTrigonometric::tantoangle[frac >> LookUpTableTrigonometricDefs::DBITS] + LookUpTableTrigonometricDefs::ANG90) >> LookUpTableTrigonometricDefs::ANGLETOFINESHIFT;

    // use as cosine
    dist = FixedPoint::fixedDiv(dx, LookUpTableTrigonometric::finesine[angle]);

    return dist;
}

int DoomPlanarGeometry::pointOnSide(fixed_t x,
                                    fixed_t y,
                                    fixed_t lineX,
                                    fixed_t lineY,
                                    fixed_t lineDx,
                                    fixed_t lineDy)
{
    fixed_t dx;
    fixed_t dy;
    fixed_t left;
    fixed_t right;

    if (!lineDx)
    {
        if (x <= lineX)
            return lineDy > 0;

        return lineDy < 0;
    }
    if (!lineDy)
    {
        if (y <= lineY)
            return lineDx < 0;

        return lineDx > 0;
    }

    dx = (x - lineX);
    dy = (y - lineY);

    // Try to quickly decide by looking at sign bits.
    if ((lineDy ^ lineDx ^ dx ^ dy) & 0x80000000)
    {
        if ((lineDy ^ dx) & 0x80000000)
        {
            // (left is negative)
            return 1;
        }
        return 0;
    }

    left = FixedPoint::fixedMul(lineDy >> FixedPointDefs::FRACBITS, dx);
    right = FixedPoint::fixedMul(dy, lineDx >> FixedPointDefs::FRACBITS);

    if (right < left)
    {
        // front side
        return 0;
    }
    // back side
    return 1;
}

fixed_t
DoomPlanarGeometry::aproxDistance(fixed_t dx,
                                  fixed_t dy)
{
    dx = abs(dx);
    dy = abs(dy);
    if (dx < dy)
        return dx + dy - (dx >> 1);
    return dx + dy - (dy >> 1);
}

int DoomPlanarGeometry::slopeOf(fixed_t dx, fixed_t dy)
{
    if (!dx)
        return VERTICAL;
    else if (!dy)
        return HORIZONTAL;
    else if (FixedPoint::fixedDiv(dy, dx) > 0)
        return POSITIVE;
    else
        return NEGATIVE;
}

int DoomPlanarGeometry::pointOnLineSide(fixed_t x, fixed_t y, fixed_t lineX, fixed_t lineY, fixed_t lineDx,
                                        fixed_t lineDy)
{
    fixed_t dx;
    fixed_t dy;
    fixed_t left;
    fixed_t right;

    if (!lineDx)
    {
        if (x <= lineX)
            return lineDy > 0;

        return lineDy < 0;
    }
    if (!lineDy)
    {
        if (y <= lineY)
            return lineDx < 0;

        return lineDx > 0;
    }

    dx = (x - lineX);
    dy = (y - lineY);

    left = FixedPoint::fixedMul(lineDy >> FixedPointDefs::FRACBITS, dx);
    right = FixedPoint::fixedMul(dy, lineDx >> FixedPointDefs::FRACBITS);

    if (right < left)
        return 0; // front side
    return 1;     // back side
}

int DoomPlanarGeometry::boxOnLineSide(const Bounds2Di &box, fixed_t lineX, fixed_t lineY, fixed_t lineDx,
                                      fixed_t lineDy, int slope)
{
    int p1 = 0;
    int p2 = 0;

    switch (slope)
    {
        case HORIZONTAL:
            p1 = box.getMaximum().y() > lineY;
            p2 = box.getMinimum().y() > lineY;
            if (lineDx < 0)
            {
                p1 ^= 1;
                p2 ^= 1;
            }
            break;

        case VERTICAL:
            p1 = box.getMaximum().x() < lineX;
            p2 = box.getMinimum().x() < lineX;
            if (lineDy < 0)
            {
                p1 ^= 1;
                p2 ^= 1;
            }
            break;

        case POSITIVE:
            p1 = pointOnLineSide(box.getMinimum().x(), box.getMaximum().y(), lineX, lineY, lineDx, lineDy);
            p2 = pointOnLineSide(box.getMaximum().x(), box.getMinimum().y(), lineX, lineY, lineDx, lineDy);
            break;

        case NEGATIVE:
            p1 = pointOnLineSide(box.getMaximum().x(), box.getMaximum().y(), lineX, lineY, lineDx, lineDy);
            p2 = pointOnLineSide(box.getMinimum().x(), box.getMinimum().y(), lineX, lineY, lineDx, lineDy);
            break;
    }

    if (p1 == p2)
        return p1;
    return -1;
}

int DoomPlanarGeometry::pointOnDivlineSide(fixed_t x,
                                           fixed_t y,
                                           const DoomDirectedLine *line)
{
    fixed_t dx;
    fixed_t dy;
    fixed_t left;
    fixed_t right;

    if (!line->getDirectionX())
    {
        if (x <= line->getX())
            return line->getDirectionY() > 0;

        return line->getDirectionY() < 0;
    }
    if (!line->getDirectionY())
    {
        if (y <= line->getY())
            return line->getDirectionX() < 0;

        return line->getDirectionX() > 0;
    }

    dx = (x - line->getX());
    dy = (y - line->getY());

    // try to quickly decide by looking at sign bits
    if ((line->getDirectionY() ^ line->getDirectionX() ^ dx ^ dy) & 0x80000000)
    {
        if ((line->getDirectionY() ^ dx) & 0x80000000)
            return 1; // (left is negative)
        return 0;
    }

    left = FixedPoint::fixedMul(line->getDirectionY() >> 8, dx >> 8);
    right = FixedPoint::fixedMul(dy >> 8, line->getDirectionX() >> 8);

    if (right < left)
        return 0; // front side
    return 1;     // back side
}

fixed_t
DoomPlanarGeometry::interceptVector(const DoomDirectedLine *v2,
                                    const DoomDirectedLine *v1)
{
    fixed_t frac;
    fixed_t num;
    fixed_t den;

    den = FixedPoint::fixedMul(v1->getDirectionY() >> 8, v2->getDirectionX()) -
          FixedPoint::fixedMul(v1->getDirectionX() >> 8, v2->getDirectionY());

    if (den == 0)
        return 0;
    //  I_Error ("P_InterceptVector: parallel");

    num = FixedPoint::fixedMul((v1->getX() - v2->getX()) >> 8, v1->getDirectionY()) +
          FixedPoint::fixedMul((v2->getY() - v1->getY()) >> 8, v1->getDirectionX());

    frac = FixedPoint::fixedDiv(num, den);

    return frac;
}
