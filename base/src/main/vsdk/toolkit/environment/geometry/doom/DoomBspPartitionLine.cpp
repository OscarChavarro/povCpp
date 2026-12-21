#include "vsdk/toolkit/environment/geometry/doom/DoomBspPartitionLine.h"

#include <cmath>

#include "java/lang/Double.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/convexPolygonClipper/ConvexWindowClipper.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/convexPolygonClipper/HomogeneousHalfSpace.h"

constexpr unsigned long DoomBspPartitionLine::MASK;

DoomBspPartitionLine *DoomBspPartitionLine::clip(const DoomBspNode &node, const Bounds2Di &window)
{
    const Vector2Di &origin = node.getPartitionOrigin();
    const Vector2Di &direction = node.getPartitionDirection();
    const double length = std::hypot(static_cast<double>(direction.x()), static_cast<double>(direction.y()));
    if ( length == 0.0 ) {
        return nullptr;
    }
    const Vector2Dd unit(direction.x() / length, direction.y() / length);
    const Vector2Di &minimum = window.getMinimum();
    const Vector2Di &maximum = window.getMaximum();
    // Every point of the window projects on the line nearer to the origin than this
    const double reach = std::hypot((minimum.x() + maximum.x()) / 2.0 - origin.x(),
        (minimum.y() + maximum.y()) / 2.0 - origin.y()) +
        std::hypot(static_cast<double>(maximum.x() - minimum.x()), static_cast<double>(maximum.y() - minimum.y())) +
        1.0;

    const PolygonVertex ends[2] = {
        vertexAt(origin.x() - reach * unit.x, origin.y() - reach * unit.y),
        vertexAt(origin.x() + reach * unit.x, origin.y() + reach * unit.y)
    };
    const HomogeneousHalfSpace sides[4] = {
        HomogeneousHalfSpace(-1.0, 0.0, 0.0, minimum.x()),
        HomogeneousHalfSpace(1.0, 0.0, 0.0, -maximum.x()),
        HomogeneousHalfSpace(0.0, -1.0, 0.0, minimum.y()),
        HomogeneousHalfSpace(0.0, 1.0, 0.0, -maximum.y())
    };
    const ScreenPolygon clipped = ConvexWindowClipper::clipToHalfSpaces(ScreenPolygon(2, MASK, ends), sides, 4);
    if ( clipped.getNumberOfVertices() == 0 ) {
        return nullptr;
    }

    Vector2Dd first;
    Vector2Dd last;
    double firstDistance = java::Double::POSITIVE_INFINITY;
    double lastDistance = -java::Double::POSITIVE_INFINITY;
    for ( int i = 0; i < clipped.getNumberOfVertices(); i++ ) {
        const PolygonVertex &vertex = clipped.getVertex(i);
        const Vector2Dd point(vertex.getSx() / vertex.getSw(), vertex.getSy() / vertex.getSw());
        const double distance = (point.x - origin.x()) * unit.x + (point.y - origin.y()) * unit.y;
        if ( distance < firstDistance ) {
            firstDistance = distance;
            first = point;
        }
        if ( distance > lastDistance ) {
            lastDistance = distance;
            last = point;
        }
    }
    return new DoomBspPartitionLine(first, last);
}

PolygonVertex DoomBspPartitionLine::vertexAt(double x, double y)
{
    return PolygonVertex(x, y, 0.0, 1.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0);
}
