#include "vsdk/toolkit/environment/geometry/doom/DoomBspLeafBoundary.h"

#include "java/lang/Math.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomBspTree.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMap.h"

constexpr int DoomBspLeafBoundary::NO_LINE_SEGMENT;
constexpr double DoomBspLeafBoundary::ON_LINE;

DoomBspLeafBoundary::DoomBspLeafBoundary(
    const DoomMap& map, const DoomBspTree& tree,
    const java::ArrayList<Vector2Dd>& polygon, int inLeaf)
    : leaf(inLeaf), corners(polygon), lineSegments(), partitionNodes()
{
    const int count = static_cast<int>(corners.size());
    for ( int i = 0; i < count; i++ ) {
        const Vector2Dd& start = corners.get(i);
        const Vector2Dd& end = corners.get((i + 1) % count);
        const int lineSegment = findLineSegment(map, start, end);
        lineSegments.add(lineSegment);
        partitionNodes.add(lineSegment == NO_LINE_SEGMENT ?
            findPartitionNode(tree, start, end) : +DoomBspTree::NO_NODE);
    }
}

int DoomBspLeafBoundary::getLeaf() const
{
    return leaf;
}

int DoomBspLeafBoundary::getEdgeCount() const
{
    return static_cast<int>(corners.size());
}

const Vector2Dd& DoomBspLeafBoundary::getEdgeStart(int edge) const
{
    return corners.get(edge);
}

const Vector2Dd& DoomBspLeafBoundary::getEdgeEnd(int edge) const
{
    return corners.get((edge + 1) % getEdgeCount());
}

bool DoomBspLeafBoundary::isWall(int edge) const
{
    return lineSegments.get(edge) != NO_LINE_SEGMENT;
}

int DoomBspLeafBoundary::getEdgeLineSegment(int edge) const
{
    return lineSegments.get(edge);
}

int DoomBspLeafBoundary::getEdgePartitionNode(int edge) const
{
    return partitionNodes.get(edge);
}

Vector2Dd DoomBspLeafBoundary::getCenter() const
{
    const int count = getEdgeCount();
    if ( count == 0 ) {
        return Vector2Dd(0.0, 0.0);
    }
    double x = 0.0;
    double y = 0.0;
    for ( int i = 0; i < count; i++ ) {
        x += corners.get(i).x;
        y += corners.get(i).y;
    }
    return Vector2Dd(x / count, y / count);
}

int DoomBspLeafBoundary::findLineSegment(const DoomMap& map,
                                         const Vector2Dd& start,
                                         const Vector2Dd& end) const
{
    const DoomBspLeaf& l = map.getLeaves().get(leaf);
    for ( int i = 0; i < l.getLineSegmentCount(); i++ ) {
        const int index = l.getFirstLineSegment() + i;
        if ( index >= map.getLineSegments().size() ) {
            break;
        }
        const DoomBspLineSegment& seg = map.getLineSegments().get(index);
        const Vector2Di& origin = map.getVertices().get(seg.getStartVertex());
        const Vector2Di direction =
            map.getVertices().get(seg.getEndVertex()).subtract(origin);
        if ( isOnLine(start, origin, direction) &&
             isOnLine(end, origin, direction) ) {
            return index;
        }
    }
    return NO_LINE_SEGMENT;
}

int DoomBspLeafBoundary::findPartitionNode(const DoomBspTree& tree,
                                           const Vector2Dd& start,
                                           const Vector2Dd& end) const
{
    int node = tree.getLeafParent(leaf);
    for ( int steps = 0;
          node != DoomBspTree::NO_NODE && steps <= tree.getNumberOfNodes();
          steps++ ) {
        const DoomBspNode& n = tree.getNode(node);
        if ( isOnLine(start, n.getPartitionOrigin(), n.getPartitionDirection()) &&
             isOnLine(end, n.getPartitionOrigin(), n.getPartitionDirection()) ) {
            return node;
        }
        node = tree.getParent(node);
    }
    return DoomBspTree::NO_NODE;
}

bool DoomBspLeafBoundary::isOnLine(const Vector2Dd& point,
                                   const Vector2Di& origin,
                                   const Vector2Di& direction)
{
    const double length = java::Math::sqrt(
        static_cast<double>(direction.x()) * direction.x() +
        static_cast<double>(direction.y()) * direction.y());
    if ( length == 0.0 ) {
        return false;
    }
    const double cross = direction.x() * (point.y - origin.y()) -
        direction.y() * (point.x - origin.x());
    return java::Math::abs(cross) / length <= ON_LINE;
}
