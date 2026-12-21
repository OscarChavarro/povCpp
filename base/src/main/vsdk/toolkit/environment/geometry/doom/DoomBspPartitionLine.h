#ifndef __DOOM_BSP_PARTITION_LINE__
#define __DOOM_BSP_PARTITION_LINE__

#include "vsdk/toolkit/common/linealAlgebra/Bounds2Di.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomBspNode.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/convexPolygonClipper/PolygonVertex.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/convexPolygonClipper/ScreenPolygon.h"

/**
The part of the partition line of a node of the BSP (`DoomBspNode`) that is
inside a rectangular window of the XY plane, such as the box of the vertices
of its map (`DoomMap::calculateVertexBounds`): the line through
`partitionOrigin` in the direction of `partitionDirection` is infinite, so it
is drawn only inside the window.

`clip` takes a segment of the line longer than the window, as a polygon of two
vertices that goes and comes back, and clips it with ConvexWindowClipper
against the four half planes of the window, in homogeneous coordinates
(x, y, 0, 1). The ends of the part are the first and the last vertex of the
result along the direction, so `start` to `end` keeps the direction of the
partition.

C++ port of Java's `vsdk.toolkit.environment.geometry.doom.DoomBspPartitionLine`.
C++ port note: `clip` gives a new object owned by the caller, or nullptr where Java gives null.
*/
class DoomBspPartitionLine {
  private:
    static constexpr unsigned long MASK = ScreenPolygon::attributeBit(PolygonVertex::SX) |
        ScreenPolygon::attributeBit(PolygonVertex::SY) | ScreenPolygon::attributeBit(PolygonVertex::SW);

    Vector2Dd start;
    Vector2Dd end;

    static PolygonVertex vertexAt(double x, double y);

  public:
    DoomBspPartitionLine(const Vector2Dd &inStart, const Vector2Dd &inEnd);

    const Vector2Dd &getStart() const;
    const Vector2Dd &getEnd() const;

    /**
    @param node the node whose partition line is clipped
    @param window the rectangle that keeps the part of the line, its sides included
    @return the part of the line inside the window, owned by the caller, or nullptr when the line does not touch the
    window or the node has no direction
    */
    static DoomBspPartitionLine *clip(const DoomBspNode &node, const Bounds2Di &window);
};

inline DoomBspPartitionLine::DoomBspPartitionLine(const Vector2Dd &inStart, const Vector2Dd &inEnd)
    : start(inStart), end(inEnd)
{
}

inline const Vector2Dd &DoomBspPartitionLine::getStart() const
{
    return start;
}

inline const Vector2Dd &DoomBspPartitionLine::getEnd() const
{
    return end;
}

#endif
