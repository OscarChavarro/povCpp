#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/gui/viewport/Viewport.h"
#include "vsdk/toolkit/gui/viewport/ViewportElementScaler.h"
#include "vsdk/toolkit/gui/viewport/ViewportSet.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"
#include "vsdk/toolkit/render/gizmo/GizmoPrimitiveSink.h"
#include "vsdk/toolkit/render/viewport/ViewportDecorationPainter.h"

// Definitions of the constants (needed by C++11 when they are odr-used)
const int ViewportDecorationPainter::BASE_TITLE_FONT_SIZE;
const int ViewportDecorationPainter::BASE_TITLE_BORDER_X;
const int ViewportDecorationPainter::BASE_TITLE_BORDER_Y;
const int ViewportDecorationPainter::GRID_CELLS;
constexpr double ViewportDecorationPainter::GRID_CELL_SIZE;
const ColorRgb ViewportDecorationPainter::GRID_COLOR(0.37, 0.37, 0.37);
const ColorRgb ViewportDecorationPainter::GRID_AXES_COLOR(0, 0, 0);
const ColorRgb ViewportDecorationPainter::SELECTED_BORDER_COLOR(1.0, 0.96, 0.0);
const ColorRgb ViewportDecorationPainter::BORDER_COLOR(0.21, 0.25, 0.29);
const ColorRgb ViewportDecorationPainter::BORDER_INTERIOR_COLOR(0, 0, 0);

ViewportDecorationPainter::ViewportDecorationPainter()
{
}

static java::ArrayList<Vector3Dd> rectangle(double x1, double y1, double x2,
                                            double y2)
{
    java::ArrayList<Vector3Dd> r;

    r.add(Vector3Dd(x1, y1, 0));
    r.add(Vector3Dd(x2, y1, 0));
    r.add(Vector3Dd(x2, y2, 0));
    r.add(Vector3Dd(x1, y2, 0));
    return r;
}

void ViewportDecorationPainter::paintBorder(GizmoPrimitiveSink* out,
    ViewportSet* viewportSet, const Viewport* viewport)
{
    if ( out == nullptr || viewportSet == nullptr || viewport == nullptr ||
         !viewport->isActive() || viewport->getBorder() <= 0 ) {
        return;
    }
    double epsilonx = 2.0 / ((double)viewportSet->getSizeXInPixels());
    double epsilony = 2.0 / ((double)viewportSet->getSizeYInPixels());
    double dx = viewport->getBorder() * epsilonx;
    double dy = viewport->getBorder() * epsilony;
    double x1 = viewport->getStartXPercent()*2 - 1;
    double y1 = viewport->getStartYPercent()*2 - 1;
    double x2 = x1 + viewport->getSizeXPercent()*2;
    double y2 = y1 + viewport->getSizeYPercent()*2;
    const ColorRgb& outer = viewportSet->isSelected(viewport) ?
        SELECTED_BORDER_COLOR : BORDER_COLOR;

    out->addPolygon(rectangle(x1, y1, x2, y2), outer, 1.0);
    out->addPolygon(rectangle(x1 + 2*dx, y1 + 2*dy, x2 - 2*dx, y2 - 2*dy),
        BORDER_INTERIOR_COLOR, 1.0);
}

Matrix4x4d ViewportDecorationPainter::calculateGridTransform(
    const Camera* camera)
{
    Matrix4x4d r = camera->getRotation();
    double yaw = java::Math::toDegrees(r.obtainEulerYawAngle());
    double pitch = java::Math::toDegrees(r.obtainEulerPitchAngle());

    if ( camera->getProjectionMode() == Camera::PROJECTION_MODE_ORTHOGONAL &&
         (pitch > -45 && pitch < 45) ) {
        if ( (yaw > 45 && yaw < 135) || (yaw < -45 && yaw > -135) ) {
            return Matrix4x4d().axisRotation(java::Math::toRadians(90), 1, 0, 0);
        }
        return Matrix4x4d().axisRotation(java::Math::toRadians(90), 0, 1, 0);
    }
    return Matrix4x4d();
}

static void addGridLine(GizmoPrimitiveSink* out, const Matrix4x4d& m,
                        double x0, double y0, double x1, double y1,
                        const ColorRgb& color)
{
    out->addSegment(m.multiply(Vector3Dd(x0, y0, 0)),
        m.multiply(Vector3Dd(x1, y1, 0)), color, 1.0, 0.0);
}

void ViewportDecorationPainter::paintGrid(GizmoPrimitiveSink* out,
                                          const Camera* camera)
{
    if ( out == nullptr || camera == nullptr ) {
        return;
    }
    Matrix4x4d m = calculateGridTransform(camera);
    int nx = GRID_CELLS;
    int ny = GRID_CELLS;
    double dx = GRID_CELL_SIZE;
    double dy = GRID_CELL_SIZE;
    double minx = -(((double)nx)/2) * dx;
    double maxx = (((double)nx)/2) * dx;
    double miny = -(((double)ny)/2) * dy;
    double maxy = (((double)ny)/2) * dy;
    int x;
    int y;

    for ( x = 0; x <= nx; x++ ) {
        if ( x == nx/2 ) continue;
        addGridLine(out, m, minx + ((double)x)*dx, miny,
            minx + ((double)x)*dx, maxy, GRID_COLOR);
    }
    for ( y = 0; y <= ny; y++ ) {
        if ( y == ny/2 ) continue;
        addGridLine(out, m, minx, minx + ((double)y)*dy, maxx,
            minx + ((double)y)*dy, GRID_COLOR);
    }
    addGridLine(out, m, minx + ((double)(nx/2))*dx, miny,
        minx + ((double)(nx/2))*dx, maxy, GRID_AXES_COLOR);
    addGridLine(out, m, minx, minx + ((double)(ny/2))*dy, maxx,
        minx + ((double)(ny/2))*dy, GRID_AXES_COLOR);
}

void ViewportDecorationPainter::paintTitle(Gizmo2DDrawList* out,
    ViewportSet* viewportSet, Viewport* viewport,
    const InputGizmo2DPainter::TextMeasurer* measurer)
{
    if ( out == nullptr || viewportSet == nullptr || viewport == nullptr ||
         measurer == nullptr ) {
        return;
    }
    ViewportElementScaler* elementScaler = viewportSet->getElementScaler();
    java::String title = viewportSet->getTitleFor(viewport);
    int fontSize = elementScaler->scaleSize(BASE_TITLE_FONT_SIZE);
    int borderx = elementScaler->scaleSize(BASE_TITLE_BORDER_X);
    int bordery = elementScaler->scaleSize(BASE_TITLE_BORDER_Y);
    int width = measurer->getTextWidth(title, fontSize);
    int height = measurer->getTextHeight(fontSize);

    // The area of the title (its border included, so it can be easily
    // pointed) is informed to the model, for interaction
    viewport->setTitleArea(0, 0, width + 2*borderx, height + 2*bordery);
    out->addOverlayLabel(borderx, height + bordery, title,
        viewportSet->getTitleColorFor(viewport), fontSize,
        Gizmo2DDrawList::Alignment::LOWER_LEFT);
}
