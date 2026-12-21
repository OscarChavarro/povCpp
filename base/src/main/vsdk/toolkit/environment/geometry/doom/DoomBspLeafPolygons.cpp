#include <cmath>

#include "vsdk/toolkit/environment/geometry/doom/DoomBspLeafPolygons.h"

const double DoomBspLeafPolygons::ON_LINE = 0.001;

DoomBspLeafPolygons::DoomBspLeafPolygons(const DoomMap &map)
    : polygons()
{
    const java::ArrayList<Vector2Di> &vertices = map.getVertices();
    for (int i = 0; i < map.getLeaves().size(); i++)
    {
        polygons.add(java::ArrayList<Vector2Dd>());
    }
    if (vertices.size() == 0 || map.getLeaves().size() == 0)
    {
        return;
    }
    Vector2Di minimum = vertices.get(0);
    Vector2Di maximum = vertices.get(0);
    for (int i = 1; i < vertices.size(); i++)
    {
        const Vector2Di &vertex = vertices.get(i);
        minimum = Vector2Di(vertex.x() < minimum.x() ? vertex.x() : minimum.x(),
                            vertex.y() < minimum.y() ? vertex.y() : minimum.y());
        maximum = Vector2Di(vertex.x() > maximum.x() ? vertex.x() : maximum.x(),
                            vertex.y() > maximum.y() ? vertex.y() : maximum.y());
    }
    const java::ArrayList<Vector2Dd> bounds = boxPolygon(Bounds2Di(minimum, maximum));
    // A map with a single leaf has no nodes
    if (map.getNodes().size() == 0)
    {
        cutLeaf(map, 0, bounds);
        return;
    }
    cutNode(map, static_cast<int>(map.getNodes().size() - 1), bounds);
}

/**
Gives each side of the node its part of the region, down to the leaves.
The boxes of the node do not cut it: they hold the segs of each side, not its
region.
*/
void DoomBspLeafPolygons::cutNode(const DoomMap &map, int child, const java::ArrayList<Vector2Dd> &region)
{
    if (DoomBspNode::isLeaf(child))
    {
        cutLeaf(map, DoomBspNode::indexOf(child), region);
        return;
    }
    if (child >= map.getNodes().size())
    {
        return;
    }
    const DoomBspNode &node = map.getNodes().get(child);
    const Vector2Dd origin(node.getPartitionOrigin().x(), node.getPartitionOrigin().y());
    const Vector2Dd direction(node.getPartitionDirection().x(), node.getPartitionDirection().y());
    // The right side (0) is where the cross product of the direction and the point is negative
    cutNode(map, node.getRightChild(), cut(region, origin, direction));
    cutNode(map, node.getLeftChild(), cut(region, origin, direction.multiply(-1.0)));
}

void DoomBspLeafPolygons::cutLeaf(const DoomMap &map, int leafIndex, const java::ArrayList<Vector2Dd> &region)
{
    if (leafIndex >= polygons.size())
    {
        return;
    }
    const DoomBspLeaf &leaf = map.getLeaves().get(leafIndex);
    java::ArrayList<Vector2Dd> polygon = region;
    for (int i = 0; i < leaf.getLineSegmentCount() && polygon.size() >= 3; i++)
    {
        const int index = leaf.getFirstLineSegment() + i;
        if (index >= map.getLineSegments().size())
        {
            break;
        }
        const DoomBspLineSegment &seg = map.getLineSegments().get(index);
        const Vector2Di &start = map.getVertices().get(seg.getStartVertex());
        const Vector2Di &end = map.getVertices().get(seg.getEndVertex());
        const Vector2Dd origin(start.x(), start.y());
        polygon = cut(polygon, origin, Vector2Dd(end.x(), end.y()).subtract(origin));
    }
    polygons.set(leafIndex, polygon.size() >= 3 ? polygon : java::ArrayList<Vector2Dd>());
}

/**
The part of the polygon on the right side of the line (Sutherland-Hodgman)
*/
java::ArrayList<Vector2Dd> DoomBspLeafPolygons::cut(const java::ArrayList<Vector2Dd> &polygon,
                                                    const Vector2Dd &origin, const Vector2Dd &direction)
{
    java::ArrayList<Vector2Dd> result;
    const double length = direction.length();
    if (length == 0.0 || polygon.size() < 3)
    {
        return polygon;
    }
    // The signed distance of each vertex to the line: positive on the left side
    java::ArrayList<double> distances;
    for (int i = 0; i < polygon.size(); i++)
    {
        const Vector2Dd relative = polygon.get(i).subtract(origin);
        const double distance = (direction.x * relative.y - direction.y * relative.x) / length;
        distances.add(std::fabs(distance) < ON_LINE ? 0.0 : distance);
    }
    for (int i = 0; i < polygon.size(); i++)
    {
        const int next = (i + 1) % static_cast<int>(polygon.size());
        const double here = distances.get(i);
        const double there = distances.get(next);
        if (here <= 0.0)
        {
            result.add(polygon.get(i));
        }
        if ((here < 0.0 && there > 0.0) || (here > 0.0 && there < 0.0))
        {
            const double t = here / (here - there);
            result.add(polygon.get(i).add(polygon.get(next).subtract(polygon.get(i)).multiply(t)));
        }
    }
    return result.size() >= 3 ? result : java::ArrayList<Vector2Dd>();
}

java::ArrayList<Vector2Dd> DoomBspLeafPolygons::boxPolygon(const Bounds2Di &box)
{
    java::ArrayList<Vector2Dd> polygon;
    polygon.add(Vector2Dd(box.getMinimum().x(), box.getMinimum().y()));
    polygon.add(Vector2Dd(box.getMaximum().x(), box.getMinimum().y()));
    polygon.add(Vector2Dd(box.getMaximum().x(), box.getMaximum().y()));
    polygon.add(Vector2Dd(box.getMinimum().x(), box.getMaximum().y()));
    return polygon;
}
