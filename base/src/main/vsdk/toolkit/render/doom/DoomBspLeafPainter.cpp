#include "vsdk/toolkit/render/doom/DoomBspLeafPainter.h"

#include "java/lang/Double.h"
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/camera/CameraRaySampler.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomBspLeafBoundary.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomBspTree.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMap.h"
#include "vsdk/toolkit/render/doom/DoomBspNodePainter.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"
#include "vsdk/toolkit/render/gizmo/Gizmo3DDrawList.h"

constexpr double DoomBspLeafPainter::WALL_WIDTH;
constexpr double DoomBspLeafPainter::OPENING_WIDTH;
constexpr double DoomBspLeafPainter::MARK_WIDTH;
constexpr double DoomBspLeafPainter::THIN_WIDTH;
constexpr double DoomBspLeafPainter::MARK_LENGTH;
constexpr double DoomBspLeafPainter::MARK_PROPORTION;
constexpr double DoomBspLeafPainter::DASH_LENGTH;
constexpr int DoomBspLeafPainter::MAXIMUM_DASHES;
constexpr int DoomBspLeafPainter::FONT_SIZE;
constexpr double DoomBspLeafPainter::LABEL_GAP;
constexpr double DoomBspLeafPainter::MINIMUM_NAMED_SIZE;
constexpr int DoomBspLeafPainter::HUD_MARGIN;
constexpr int DoomBspLeafPainter::HUD_TOP;
constexpr int DoomBspLeafPainter::HUD_ROW_HEIGHT;
constexpr int DoomBspLeafPainter::HUD_FONT_SIZE;

namespace {

const ColorRgb YELLOW(1.0, 1.0, 0.0);
const ColorRgb CYAN(0.0, 1.0, 1.0);
const ColorRgb WHITE(1.0, 1.0, 1.0);

}

void DoomBspLeafPainter::paintLeaf(Gizmo3DDrawList* out, const DoomMap& map,
                                   const DoomBspLeafBoundary& boundary,
                                   double height, const Camera* camera,
                                   bool alone)
{
    const CameraRaySampler view(*camera);
    const double near = camera->getNearPlaneDistance();
    java::ArrayList<Vector3Dd> triangles;

    for ( int i = 0; i < boundary.getEdgeCount(); i++ ) {
        if ( !boundary.isWall(i) ) {
            addDashes(&triangles, boundary.getEdgeStart(i),
                boundary.getEdgeEnd(i), height,
                alone ? OPENING_WIDTH : THIN_WIDTH, view, near);
        }
    }
    addAll(out, &triangles, CYAN);

    const DoomBspLeaf& leaf = map.getLeaves().get(boundary.getLeaf());
    for ( int i = 0; i < leaf.getLineSegmentCount(); i++ ) {
        const int index = leaf.getFirstLineSegment() + i;
        if ( index >= map.getLineSegments().size() ) {
            break;
        }
        const Vector2Dd start = startOf(map, index);
        const Vector2Dd end = endOf(map, index);
        DoomBspNodePainter::addBand(&triangles, start, end, height,
            alone ? WALL_WIDTH : THIN_WIDTH, true, view, near);
        if ( alone ) {
            addMark(&triangles, start, end, height, view, near);
        }
    }
    addAll(out, &triangles, YELLOW);
}

void DoomBspLeafPainter::paintLabels(Gizmo2DDrawList* out, const DoomMap& map,
                                     const DoomBspLeafBoundary& boundary,
                                     double height, Camera* camera, bool alone)
{
    if ( boundary.getEdgeCount() == 0 ||
         (!alone && !isWideOnTheScreen(boundary, height, camera)) ) {
        return;
    }
    addLabel(out, boundary.getCenter(), height, camera,
        getName(boundary.getLeaf()), WHITE);
    if ( !alone ) {
        return;
    }
    const CameraRaySampler view(*camera);
    const double near = camera->getNearPlaneDistance();
    const DoomBspLeaf& leaf = map.getLeaves().get(boundary.getLeaf());
    for ( int i = 0; i < leaf.getLineSegmentCount(); i++ ) {
        const int index = leaf.getFirstLineSegment() + i;
        if ( index >= map.getLineSegments().size() ) {
            break;
        }
        const Vector2Dd start = startOf(map, index);
        const Vector2Dd end = endOf(map, index);
        const Vector2Dd middle = start.add(end).multiply(0.5);
        const double distance = (MARK_LENGTH + LABEL_GAP + FONT_SIZE / 2.0) *
            DoomBspNodePainter::unitsPerPixel(middle, height, view, near);
        addLabel(out, middle.add(rightOf(start, end).multiply(distance)),
            height, camera, java::String::valueOf(index), YELLOW);
    }
    for ( int i = 0; i < boundary.getEdgeCount(); i++ ) {
        if ( boundary.isWall(i) ||
             boundary.getEdgePartitionNode(i) == DoomBspTree::NO_NODE ) {
            continue;
        }
        const Vector2Dd& start = boundary.getEdgeStart(i);
        const Vector2Dd& end = boundary.getEdgeEnd(i);
        const Vector2Dd middle = start.add(end).multiply(0.5);
        const double distance = (LABEL_GAP + FONT_SIZE / 2.0) *
            DoomBspNodePainter::unitsPerPixel(middle, height, view, near);
        // The polygon goes counterclockwise, so the inside of an edge is at its left
        addLabel(out, middle.subtract(rightOf(start, end).multiply(distance)),
            height, camera,
            java::String("node ") +
                java::String::valueOf(boundary.getEdgePartitionNode(i)),
            CYAN);
    }
}

void DoomBspLeafPainter::paintHud(Gizmo2DDrawList* out, const DoomMap& map,
                                  const DoomBspLeafBoundary& boundary)
{
    paintHud(out, map, boundary, -1);
}

void DoomBspLeafPainter::paintHud(Gizmo2DDrawList* out, const DoomMap& map,
                                  const DoomBspLeafBoundary& boundary,
                                  int selectedLineSegment)
{
    const java::ArrayList<java::String> rows = getHudRows(map, boundary);
    const int walls = countLineSegments(map, boundary.getLeaf());
    const int selectedRow = selectedLineSegment -
        map.getLeaves().get(boundary.getLeaf()).getFirstLineSegment() + 1;
    for ( int i = 0; i < rows.size(); i++ ) {
        const bool white = i == 0 || (i == selectedRow && i <= walls);
        const ColorRgb& color = white ? WHITE : (i <= walls ? YELLOW : CYAN);
        out->addOverlayLabel(HUD_MARGIN, HUD_TOP + (i + 1) * HUD_ROW_HEIGHT,
            rows.get(i), color, HUD_FONT_SIZE,
            Gizmo2DDrawList::Alignment::LOWER_LEFT);
    }
}

java::ArrayList<java::String> DoomBspLeafPainter::getHudRows(
    const DoomMap& map, const DoomBspLeafBoundary& boundary)
{
    java::ArrayList<java::String> rows;
    const int leafIndex = boundary.getLeaf();
    const DoomBspLeaf& leaf = map.getLeaves().get(leafIndex);
    const int count = countLineSegments(map, leafIndex);
    rows.add(java::String("Sub sector ") + getName(leafIndex) +
        (count > 0 ? java::String(", sector ") +
            java::String::valueOf(map.getLeafSector(leafIndex)) :
            java::String("")));
    for ( int i = 0; i < count; i++ ) {
        const int index = leaf.getFirstLineSegment() + i;
        const DoomBspLineSegment& seg = map.getLineSegments().get(index);
        rows.add(java::String("seg ") + java::String::valueOf(index) +
            ": vertex " + java::String::valueOf(seg.getStartVertex()) +
            " to " + java::String::valueOf(seg.getEndVertex()) +
            ", lineDef " + java::String::valueOf(seg.getLine()) + ", " +
            (seg.getSide() == 0 ? "front" : "back"));
    }
    for ( int i = 0; i < boundary.getEdgeCount(); i++ ) {
        if ( !boundary.isWall(i) ) {
            const int node = boundary.getEdgePartitionNode(i);
            rows.add(node == DoomBspTree::NO_NODE ?
                java::String("opening: box of the map") :
                java::String("opening: partition of node ") +
                    java::String::valueOf(node));
        }
    }
    return rows;
}

double DoomBspLeafPainter::getFigureHeight(const DoomMap& map, int leaf)
{
    if ( map.getLeaves().get(leaf).getLineSegmentCount() == 0 ) {
        return 0.0;
    }
    return map.getSectors().get(map.getLeafSector(leaf)).getFloorHeight();
}

java::String DoomBspLeafPainter::getName(int leaf)
{
    return java::String("s") + java::String::valueOf(leaf);
}

int DoomBspLeafPainter::countLineSegments(const DoomMap& map, int leafIndex)
{
    const DoomBspLeaf& leaf = map.getLeaves().get(leafIndex);
    const int available = static_cast<int>(map.getLineSegments().size()) -
        leaf.getFirstLineSegment();
    return java::Math::max(0,
        java::Math::min(leaf.getLineSegmentCount(), available));
}

bool DoomBspLeafPainter::isWideOnTheScreen(const DoomBspLeafBoundary& boundary,
                                           double height, Camera* camera)
{
    double minimumX = java::Double::MAX_VALUE;
    double minimumY = java::Double::MAX_VALUE;
    double maximumX = -java::Double::MAX_VALUE;
    double maximumY = -java::Double::MAX_VALUE;
    for ( int i = 0; i < boundary.getEdgeCount(); i++ ) {
        const Vector2Dd& corner = boundary.getEdgeStart(i);
        Vector3Dd pixel;
        if ( !camera->projectPoint(Vector3Dd(corner.x, corner.y, height),
                                   &pixel) ) {
            return false;
        }
        minimumX = java::Math::min(minimumX, pixel.x());
        minimumY = java::Math::min(minimumY, pixel.y());
        maximumX = java::Math::max(maximumX, pixel.x());
        maximumY = java::Math::max(maximumY, pixel.y());
    }
    return maximumX - minimumX >= MINIMUM_NAMED_SIZE &&
        maximumY - minimumY >= MINIMUM_NAMED_SIZE;
}

void DoomBspLeafPainter::addLabel(Gizmo2DDrawList* out, const Vector2Dd& point,
                                  double height, Camera* camera,
                                  const java::String& text,
                                  const ColorRgb& color)
{
    Vector3Dd pixel;
    if ( camera->projectPoint(Vector3Dd(point.x, point.y, height), &pixel) ) {
        out->addOverlayLabel(pixel.x(), pixel.y(), text, color, FONT_SIZE,
            Gizmo2DDrawList::Alignment::CENTER);
    }
}

void DoomBspLeafPainter::addAll(Gizmo3DDrawList* out,
                                java::ArrayList<Vector3Dd>* triangles,
                                const ColorRgb& color)
{
    if ( !triangles->isEmpty() ) {
        out->addTriangles(*triangles, color, 1.0);
        triangles->clear();
    }
}

void DoomBspLeafPainter::addDashes(java::ArrayList<Vector3Dd>* triangles,
                                   const Vector2Dd& start, const Vector2Dd& end,
                                   double height, double width,
                                   const CameraRaySampler& view, double near)
{
    const double length = end.subtract(start).length();
    if ( length == 0.0 ) {
        return;
    }
    const Vector2Dd middle = start.add(end).multiply(0.5);
    const double dash = java::Math::max(
        DASH_LENGTH *
            DoomBspNodePainter::unitsPerPixel(middle, height, view, near),
        length / (2.0 * MAXIMUM_DASHES));
    const Vector2Dd along = end.subtract(start).multiply(1.0 / length);
    for ( double from = 0.0; from < length; from += 2.0 * dash ) {
        DoomBspNodePainter::addBand(triangles,
            start.add(along.multiply(from)),
            start.add(along.multiply(java::Math::min(length, from + dash))),
            height, width, false, view, near);
    }
}

void DoomBspLeafPainter::addMark(java::ArrayList<Vector3Dd>* triangles,
                                 const Vector2Dd& start, const Vector2Dd& end,
                                 double height, const CameraRaySampler& view,
                                 double near)
{
    const double length = end.subtract(start).length();
    if ( length == 0.0 ) {
        return;
    }
    const Vector2Dd middle = start.add(end).multiply(0.5);
    const double markLength = java::Math::min(
        MARK_LENGTH *
            DoomBspNodePainter::unitsPerPixel(middle, height, view, near),
        MARK_PROPORTION * length);
    DoomBspNodePainter::addBand(triangles, middle,
        middle.add(rightOf(start, end).multiply(markLength)), height,
        MARK_WIDTH, false, view, near);
}

Vector2Dd DoomBspLeafPainter::rightOf(const Vector2Dd& start,
                                      const Vector2Dd& end)
{
    const Vector2Dd direction = end.subtract(start);
    const double length = direction.length();
    return length == 0.0 ? Vector2Dd(0.0, 0.0) :
        Vector2Dd(direction.y / length, -direction.x / length);
}

Vector2Dd DoomBspLeafPainter::startOf(const DoomMap& map, int lineSegment)
{
    const Vector2Di& vertex = map.getVertices().get(
        map.getLineSegments().get(lineSegment).getStartVertex());
    return Vector2Dd(vertex.x(), vertex.y());
}

Vector2Dd DoomBspLeafPainter::endOf(const DoomMap& map, int lineSegment)
{
    const Vector2Di& vertex = map.getVertices().get(
        map.getLineSegments().get(lineSegment).getEndVertex());
    return Vector2Dd(vertex.x(), vertex.y());
}
