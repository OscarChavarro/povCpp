#include "vsdk/toolkit/render/doom/DoomBspTreePainter.h"

#include "java/lang/Math.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomBspNode.h"
#include "vsdk/toolkit/render/doom/DoomBspNodePainter.h"
#include "vsdk/toolkit/render/doom/DoomBspTreeLayout.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"

constexpr double DoomBspTreePainter::NODE_FONT_SIZE;
constexpr double DoomBspTreePainter::LEAF_FONT_SIZE;
constexpr int DoomBspTreePainter::MINIMUM_FONT_SIZE;
constexpr double DoomBspTreePainter::SELECTION_WIDTH;

namespace {

const ColorRgb ARC_COLOR(0.55, 0.57, 0.6);
const ColorRgb FRAME_COLOR(0.25, 0.27, 0.3);
const ColorRgb TEXT_COLOR(0.0, 0.0, 0.0);

}

void DoomBspTreePainter::paintTree(Gizmo2DDrawList* out,
                                   const DoomBspTreeLayout& layout,
                                   const ColorRgb* const* selections,
                                   int numberOfSelections,
                                   const ColorRgb* const* leafSelections,
                                   int numberOfLeafSelections, double centerX,
                                   double centerY, double scale,
                                   double viewWidth, double viewHeight)
{
    const View view(centerX, centerY, scale, viewWidth, viewHeight);
    for ( int box = 1; box < layout.getNumberOfBoxes(); box++ ) {
        const int parent = layout.getParent(box);
        const double x0 = view.x(layout.getX(parent));
        const double y0 =
            view.y(layout.getY(parent) + layout.getHeight(parent) / 2.0);
        const double x1 = view.x(layout.getX(box));
        const double y1 = view.y(layout.getY(box) - layout.getHeight(box) / 2.0);
        if ( view.sees(java::Math::min(x0, x1), java::Math::min(y0, y1),
                       java::Math::max(x0, x1), java::Math::max(y0, y1)) ) {
            out->addOverlayLine(x0, y0, x1, y1, ARC_COLOR, 1.0);
        }
    }
    for ( int box = 0; box < layout.getNumberOfBoxes(); box++ ) {
        paintBox(out, layout, box, layout.isLeaf(box) ?
            selectionOf(layout, box, leafSelections, numberOfLeafSelections) :
            selectionOf(layout, box, selections, numberOfSelections), view);
    }
}

void DoomBspTreePainter::toDrawing(double pixelX, double pixelY,
                                   double centerX, double centerY,
                                   double scale, double viewWidth,
                                   double viewHeight, double outPoint[2])
{
    outPoint[0] = centerX + (pixelX - viewWidth / 2.0) / scale;
    outPoint[1] = centerY + (pixelY - viewHeight / 2.0) / scale;
}

const ColorRgb* DoomBspTreePainter::selectionOf(
    const DoomBspTreeLayout& layout, int box, const ColorRgb* const* selections,
    int numberOfSelections)
{
    if ( selections == nullptr ||
         layout.getElement(box) >= numberOfSelections ) {
        return nullptr;
    }
    return selections[layout.getElement(box)];
}

void DoomBspTreePainter::paintBox(Gizmo2DDrawList* out,
                                  const DoomBspTreeLayout& layout, int box,
                                  const ColorRgb* selection, const View& view)
{
    const double width = layout.getWidth(box) * view.getScale();
    const double height = layout.getHeight(box) * view.getScale();
    const double left = view.x(layout.getX(box)) - width / 2.0;
    const double top = view.y(layout.getY(box)) - height / 2.0;
    const double border = selection == nullptr ? 1.0 : SELECTION_WIDTH;
    if ( !view.sees(left - border, top - border, left + width + border,
                    top + height + border) ) {
        return;
    }
    out->addOverlayRectangle(left - border, top - border,
        width + 2.0 * border, height + 2.0 * border,
        selection == nullptr ? FRAME_COLOR : *selection);
    out->addOverlayRectangle(left, top, width, height, layout.getColor(box));
    const int fontSize = static_cast<int>(java::Math::round(
        (layout.isLeaf(box) ? LEAF_FONT_SIZE : NODE_FONT_SIZE) *
        view.getScale()));
    if ( fontSize >= MINIMUM_FONT_SIZE ) {
        const java::String text = DoomBspNodePainter::getChildName(
            layout.isLeaf(box) ?
                layout.getElement(box) | DoomBspNode::LEAF_FLAG :
                layout.getElement(box));
        out->addOverlayLabel(left + width / 2.0, top + height / 2.0, text,
            TEXT_COLOR, fontSize, Gizmo2DDrawList::Alignment::CENTER);
    }
}

DoomBspTreePainter::View::View(double inCenterX, double inCenterY,
                               double inScale, double inWidth,
                               double inHeight)
    : centerX(inCenterX), centerY(inCenterY), scale(inScale), width(inWidth),
      height(inHeight)
{
}

double DoomBspTreePainter::View::getScale() const
{
    return scale;
}

double DoomBspTreePainter::View::x(double drawingX) const
{
    return (drawingX - centerX) * scale + width / 2.0;
}

double DoomBspTreePainter::View::y(double drawingY) const
{
    return (drawingY - centerY) * scale + height / 2.0;
}

bool DoomBspTreePainter::View::sees(double left, double top, double right,
                                    double bottom) const
{
    return right >= 0.0 && bottom >= 0.0 && left <= width && top <= height;
}
