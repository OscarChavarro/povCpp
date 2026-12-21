#include "vsdk/toolkit/gui/viewer/doom/DoomMapWallPicker.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/camera/CameraRaySampler.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMap.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/scene/doom/DoomMapSurfaces.h"

constexpr int DoomMapWallPicker::NONE;
constexpr int DoomMapWallPicker::NOTHING_YET;
constexpr double DoomMapWallPicker::REACH;
constexpr double DoomMapWallPicker::ROUNDING;

DoomMapWallPicker::DoomMapWallPicker(const DoomMap& inMap,
                                     const DoomMapMedia& inMedia)
    : map(inMap), media(inMedia), sector(NONE), leaf(NONE),
      lineSegment(NONE)
{
}

int DoomMapWallPicker::pick(Camera* camera, double x, double y) const
{
    camera->updateVectors();
    return pickAlong(CameraRaySampler(*camera).generateRay(x, y));
}

int DoomMapWallPicker::pickAlong(const Ray& ray) const
{
    sector = NONE;
    leaf = NONE;
    lineSegment = NONE;
    if ( map.getLeaves().size() == 0 ) {
        return NONE;
    }
    // A map with a single leaf has no nodes
    const int root = map.getNodes().size() == 0 ?
        +DoomBspNode::LEAF_FLAG : static_cast<int>(map.getNodes().size()) - 1;
    const int found = walk(root, ray, 0.0, REACH);
    return found == NOTHING_YET ? +NONE : found;
}

int DoomMapWallPicker::pickSector(Camera* camera, double x, double y) const
{
    camera->updateVectors();
    return pickSectorAlong(CameraRaySampler(*camera).generateRay(x, y));
}

int DoomMapWallPicker::pickSectorAlong(const Ray& ray) const
{
    pickAlong(ray);
    return sector;
}

int DoomMapWallPicker::pickLeaf(Camera* camera, double x, double y) const
{
    camera->updateVectors();
    return pickLeafAlong(CameraRaySampler(*camera).generateRay(x, y));
}

int DoomMapWallPicker::pickLeafAlong(const Ray& ray) const
{
    pickAlong(ray);
    return leaf;
}

int DoomMapWallPicker::pickLineSegment(Camera* camera, double x,
                                       double y) const
{
    camera->updateVectors();
    return pickLineSegmentAlong(CameraRaySampler(*camera).generateRay(x, y));
}

int DoomMapWallPicker::pickLineSegmentAlong(const Ray& ray) const
{
    pickAlong(ray);
    return lineSegment;
}

int DoomMapWallPicker::walk(int child, const Ray& ray, double from,
                            double to) const
{
    if ( DoomBspNode::isLeaf(child) ) {
        return walkLeaf(DoomBspNode::indexOf(child), ray, from, to);
    }
    const DoomBspNode& node = map.getNodes().get(child);
    const Vector2Di& origin = node.getPartitionOrigin();
    const Vector2Di& direction = node.getPartitionDirection();
    const double atStart = crossFrom(origin, direction, ray);
    const double perUnit = crossAlong(direction, ray);
    const double crossing = perUnit == 0.0 ? to : -atStart / perUnit;
    const bool isCrossed = crossing > from && crossing < to;
    const double middle = (from + (isCrossed ? crossing : to)) / 2.0;
    // The right side (0) is where the cross product is negative
    const int near = atStart + middle * perUnit < 0.0 ? 0 : 1;
    if ( !isCrossed ) {
        return walk(node.getChild(near), ray, from, to);
    }
    const int found = walk(node.getChild(near), ray, from, crossing);
    return found != NOTHING_YET ?
        found : walk(node.getChild(near ^ 1), ray, crossing, to);
}

int DoomMapWallPicker::walkLeaf(int leafIndex, const Ray& ray, double from,
                                double to) const
{
    const DoomBspLeaf& leaf = map.getLeaves().get(leafIndex);
    int found = NOTHING_YET;
    int seen = NONE;
    int wall = NONE;
    double nearest = flatAlong(leafIndex, ray, from, to);
    if ( nearest <= to ) {
        found = NONE;
        seen = map.getLeafSector(leafIndex);
    }
    for ( int i = 0; i < leaf.getLineSegmentCount(); i++ ) {
        const int segIndex = leaf.getFirstLineSegment() + i;
        const DoomBspLineSegment& seg = map.getLineSegments().get(segIndex);
        const Vector2Di& start = map.getVertices().get(seg.getStartVertex());
        const Vector2Di direction =
            map.getVertices().get(seg.getEndVertex()).subtract(start);
        const double perUnit = crossAlong(direction, ray);
        if ( perUnit == 0.0 ) {
            continue;
        }
        // Also from its back, as it is drawn: such walls are seen over the ceilings of the sky
        const double crossing = -crossFrom(start, direction, ray) / perUnit;
        if ( crossing < 0.0 || crossing < from - ROUNDING ||
             crossing > to + ROUNDING || crossing >= nearest ) {
            continue;
        }
        if ( hasWallAt(segIndex,
                 ray.getOrigin().add(ray.getDirection().multiply(crossing))) ) {
            nearest = crossing;
            found = map.getLines().get(seg.getLine()).getSide(seg.getSide());
            seen = map.getLineSegmentFrontSector(segIndex);
            wall = segIndex;
        }
    }
    if ( found != NOTHING_YET ) {
        sector = seen;
        this->leaf = leafIndex;
        lineSegment = wall;
    }
    return found;
}

double DoomMapWallPicker::flatAlong(int leafIndex, const Ray& ray, double from,
                                    double to) const
{
    const double none = REACH * 2.0;
    const int sectorIndex = map.getLeafSector(leafIndex);
    const double rise = ray.getDirection().z();
    if ( sectorIndex == DoomMap::NO_SECTOR || rise == 0.0 ) {
        return none;
    }
    const DoomSector& sector = map.getSectors().get(sectorIndex);
    const java::String& flat =
        rise < 0.0 ? sector.getFloorFlat() : sector.getCeilingFlat();
    const int height =
        rise < 0.0 ? sector.getFloorHeight() : sector.getCeilingHeight();
    const double distance = (height - ray.getOrigin().z()) / rise;
    if ( flat.equalsIgnoreCase(map.getSkyBackground().getFlat()) ||
         distance < 0.0 || distance < from || distance > to ) {
        return none;
    }
    // The leaf is at the right side of all its segs
    const DoomBspLeaf& leaf = map.getLeaves().get(leafIndex);
    for ( int i = 0; i < leaf.getLineSegmentCount(); i++ ) {
        const DoomBspLineSegment& seg =
            map.getLineSegments().get(leaf.getFirstLineSegment() + i);
        const Vector2Di& start = map.getVertices().get(seg.getStartVertex());
        const Vector2Di direction =
            map.getVertices().get(seg.getEndVertex()).subtract(start);
        if ( crossFrom(start, direction, ray) +
                 distance * crossAlong(direction, ray) > 0.0 ) {
            return none;
        }
    }
    return distance;
}

bool DoomMapWallPicker::hasWallAt(int segIndex, const Vector3Dd& point) const
{
    const DoomMapSurfaces wall =
        DoomMapSurfaces::ofLineSegment(map, media, segIndex);
    for ( int i = 0; i < wall.getSurfaceCount(); i++ ) {
        if ( isInside(wall.getSurface(i), point) ) {
            return true;
        }
    }
    return false;
}

bool DoomMapWallPicker::isInside(const DoomSurface& wall,
                                 const Vector3Dd& point)
{
    const java::ArrayList<Vector3Dd>& corners = wall.getVertices();
    const Vector3Dd along = corners.get(1).subtract(corners.get(0));
    const double projected = point.subtract(corners.get(0)).dotProduct(along);
    return projected >= 0.0 && projected <= along.dotProduct(along) &&
        point.z() >= corners.get(0).z() && point.z() <= corners.get(2).z();
}

double DoomMapWallPicker::crossFrom(const Vector2Di& start,
                                    const Vector2Di& direction, const Ray& ray)
{
    return direction.x() * (ray.getOrigin().y() - start.y()) -
        direction.y() * (ray.getOrigin().x() - start.x());
}

double DoomMapWallPicker::crossAlong(const Vector2Di& direction,
                                     const Ray& ray)
{
    return direction.x() * ray.getDirection().y() -
        direction.y() * ray.getDirection().x();
}
