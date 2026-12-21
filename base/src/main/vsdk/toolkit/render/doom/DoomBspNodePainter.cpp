#include "vsdk/toolkit/render/doom/DoomBspNodePainter.h"

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/common/linealAlgebra/Bounds2Di.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/camera/CameraRaySampler.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomBspNode.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomBspPartitionLine.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"
#include "vsdk/toolkit/render/gizmo/Gizmo3DDrawList.h"

constexpr double DoomBspNodePainter::ORIGIN_SIZE;
constexpr double DoomBspNodePainter::ARROW_WIDTH;
constexpr double DoomBspNodePainter::PARTITION_WIDTH;
constexpr double DoomBspNodePainter::FRAME_WIDTH;
constexpr double DoomBspNodePainter::HEAD_LENGTH;
constexpr double DoomBspNodePainter::HEAD_WIDTH;
constexpr double DoomBspNodePainter::HEAD_PROPORTION;
constexpr int DoomBspNodePainter::FONT_SIZE;
constexpr double DoomBspNodePainter::LABEL_GAP;

namespace {

const ColorRgb YELLOW(1.0, 1.0, 0.0);
const ColorRgb CYAN(0.0, 1.0, 1.0);
const ColorRgb MAGENTA(1.0, 0.0, 1.0);
const ColorRgb WHITE(1.0, 1.0, 1.0);

Vector2Dd toPoint(const Vector2Di& vector)
{
    return Vector2Dd(vector.x(), vector.y());
}

}

void DoomBspNodePainter::paintNode(Gizmo3DDrawList* out,
                                   const DoomBspNode& node,
                                   const DoomBspPartitionLine* partition,
                                   double height, const Camera* camera,
                                   const ColorRgb* rightColor,
                                   const ColorRgb* leftColor)
{
    const CameraRaySampler view(*camera);
    const double near = camera->getNearPlaneDistance();
    java::ArrayList<Vector3Dd> triangles;

    addFrame(&triangles, node.getRightBounds(), height, view, near);
    addAll(out, &triangles, orYellow(rightColor));
    addFrame(&triangles, node.getLeftBounds(), height, view, near);
    addAll(out, &triangles, orYellow(leftColor));

    if ( partition != nullptr ) {
        addBand(&triangles, partition->getStart(), partition->getEnd(), height,
            PARTITION_WIDTH, false, view, near);
        addAll(out, &triangles, CYAN);
    }

    addArrow(&triangles, node, height, view, near);
    const Vector2Dd origin = toPoint(node.getPartitionOrigin());
    const double half =
        ORIGIN_SIZE / 2.0 * unitsPerPixel(origin, height, view, near);
    addQuadrilateral(&triangles, height,
        Vector2Dd(origin.x - half, origin.y - half),
        Vector2Dd(origin.x + half, origin.y - half),
        Vector2Dd(origin.x + half, origin.y + half),
        Vector2Dd(origin.x - half, origin.y + half));
    addAll(out, &triangles, MAGENTA);
}

void DoomBspNodePainter::paintLabels(Gizmo2DDrawList* out, int index,
                                     bool root, const DoomBspNode& node,
                                     double height, Camera* camera,
                                     const ColorRgb* rightColor,
                                     const ColorRgb* leftColor)
{
    const Vector2Di& origin = node.getPartitionOrigin();
    Vector3Dd pixel;
    if ( camera->projectPoint(Vector3Dd(origin.x(), origin.y(), height),
                              &pixel) ) {
        out->addOverlayLabel(pixel.x() + ORIGIN_SIZE / 2.0 + LABEL_GAP,
            pixel.y() + FONT_SIZE / 2.0, getName(index, root), WHITE,
            FONT_SIZE, Gizmo2DDrawList::Alignment::LOWER_LEFT);
    }
    addFrameLabel(out, node.getRightBounds(),
        java::String("right: ") + getChildName(node.getRightChild()),
        orYellow(rightColor), height, camera);
    addFrameLabel(out, node.getLeftBounds(),
        java::String("left: ") + getChildName(node.getLeftChild()),
        orYellow(leftColor), height, camera);
}

java::String DoomBspNodePainter::getName(int index, bool root)
{
    return root ? java::String::valueOf(index) + " (root)" :
        java::String::valueOf(index);
}

java::String DoomBspNodePainter::getChildName(int child)
{
    return DoomBspNode::isLeaf(child) ?
        java::String("s") + java::String::valueOf(DoomBspNode::indexOf(child)) :
        java::String::valueOf(child);
}

ColorRgb DoomBspNodePainter::orYellow(const ColorRgb* color)
{
    return color == nullptr ? YELLOW : *color;
}

void DoomBspNodePainter::addFrameLabel(Gizmo2DDrawList* out,
                                       const Bounds2Di& bounds,
                                       const java::String& text,
                                       const ColorRgb& color, double height,
                                       Camera* camera)
{
    Vector3Dd corner;
    if ( camera->projectPoint(Vector3Dd(bounds.getMinimum().x(),
                                        bounds.getMaximum().y(), height),
                              &corner) ) {
        out->addOverlayLabel(corner.x() + LABEL_GAP,
            corner.y() + LABEL_GAP + FONT_SIZE, text, color, FONT_SIZE,
            Gizmo2DDrawList::Alignment::LOWER_LEFT);
    }
}

void DoomBspNodePainter::addAll(Gizmo3DDrawList* out,
                                java::ArrayList<Vector3Dd>* triangles,
                                const ColorRgb& color)
{
    out->addTriangles(*triangles, color, 1.0);
    triangles->clear();
}

void DoomBspNodePainter::addFrame(java::ArrayList<Vector3Dd>* triangles,
                                  const Bounds2Di& bounds, double height,
                                  const CameraRaySampler& view, double near)
{
    const Vector2Dd corners[4] = {
        Vector2Dd(bounds.getMinimum().x(), bounds.getMinimum().y()),
        Vector2Dd(bounds.getMaximum().x(), bounds.getMinimum().y()),
        Vector2Dd(bounds.getMaximum().x(), bounds.getMaximum().y()),
        Vector2Dd(bounds.getMinimum().x(), bounds.getMaximum().y())
    };
    for ( int i = 0; i < 4; i++ ) {
        addBand(triangles, corners[i], corners[(i + 1) % 4], height,
            FRAME_WIDTH, true, view, near);
    }
}

void DoomBspNodePainter::addArrow(java::ArrayList<Vector3Dd>* triangles,
                                  const DoomBspNode& node, double height,
                                  const CameraRaySampler& view, double near)
{
    const Vector2Dd origin = toPoint(node.getPartitionOrigin());
    const Vector2Dd tip = origin.add(toPoint(node.getPartitionDirection()));
    const double length = tip.subtract(origin).length();
    if ( length == 0.0 ) {
        return;
    }
    const Vector2Dd along = tip.subtract(origin).multiply(1.0 / length);
    const Vector2Dd across(-along.y, along.x);
    const double headLength = java::Math::min(
        HEAD_LENGTH * unitsPerPixel(tip, height, view, near),
        HEAD_PROPORTION * length);
    const double headHalfWidth = headLength * HEAD_WIDTH / HEAD_LENGTH / 2.0;
    const Vector2Dd base = tip.subtract(along.multiply(headLength));

    addBand(triangles, origin, base, height, ARROW_WIDTH, false, view, near);
    triangles->add(at(tip, height));
    triangles->add(at(base.add(across.multiply(headHalfWidth)), height));
    triangles->add(at(base.subtract(across.multiply(headHalfWidth)), height));
}

void DoomBspNodePainter::addBand(java::ArrayList<Vector3Dd>* triangles,
                                 const Vector2Dd& from, const Vector2Dd& to,
                                 double height, double width, bool capped,
                                 const CameraRaySampler& view, double near)
{
    const double length = to.subtract(from).length();
    if ( length == 0.0 ) {
        return;
    }
    const Vector2Dd along = to.subtract(from).multiply(1.0 / length);
    const Vector2Dd across(-along.y, along.x);
    const double fromHalf =
        width / 2.0 * unitsPerPixel(from, height, view, near);
    const double toHalf = width / 2.0 * unitsPerPixel(to, height, view, near);
    const Vector2Dd start =
        capped ? from.subtract(along.multiply(fromHalf)) : from;
    const Vector2Dd end = capped ? to.add(along.multiply(toHalf)) : to;

    addQuadrilateral(triangles, height,
        start.subtract(across.multiply(fromHalf)),
        end.subtract(across.multiply(toHalf)),
        end.add(across.multiply(toHalf)),
        start.add(across.multiply(fromHalf)));
}

void DoomBspNodePainter::addQuadrilateral(
    java::ArrayList<Vector3Dd>* triangles, double height, const Vector2Dd& a,
    const Vector2Dd& b, const Vector2Dd& c, const Vector2Dd& d)
{
    triangles->add(at(a, height));
    triangles->add(at(b, height));
    triangles->add(at(c, height));
    triangles->add(at(a, height));
    triangles->add(at(c, height));
    triangles->add(at(d, height));
}

double DoomBspNodePainter::unitsPerPixel(const Vector2Dd& point,
                                         double height,
                                         const CameraRaySampler& view,
                                         double near)
{
    const double pixel = view.getViewPlaneHeight() /
        java::Math::max(1.0, view.getViewportYSize());
    if ( view.getProjectionMode() == Camera::PROJECTION_MODE_ORTHOGONAL ) {
        return pixel;
    }
    const double depth = at(point, height).subtract(view.getEyePosition())
        .dotProduct(view.getFront());
    return pixel * java::Math::max(near, depth);
}

Vector3Dd DoomBspNodePainter::at(const Vector2Dd& point, double height)
{
    return Vector3Dd(point.x, point.y, height);
}
