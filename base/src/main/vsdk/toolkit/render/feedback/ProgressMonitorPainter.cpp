#include "vsdk/toolkit/render/feedback/ProgressMonitorPainter.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/gui/feedback/ProgressMonitor.h"
#include "vsdk/toolkit/render/gizmo/GizmoPrimitiveSink.h"

const ColorRgb ProgressMonitorPainter::FRAME_COLOR(
    0, (float)0x51/(float)0xFF, (float)0x5B/(float)0xFF);
const ColorRgb ProgressMonitorPainter::BACKGROUND_COLOR(
    (float)0xFD/(float)0xFF, (float)0x98/(float)0xFF, (float)0xA1/(float)0xFF);
const ColorRgb ProgressMonitorPainter::BAR_COLOR(0, 1, 0);

void ProgressMonitorPainter::paint(GizmoPrimitiveSink* out,
                                   ProgressMonitor* monitor, double x0,
                                   double y0, double xSize, double ySize)
{
    if ( out == nullptr || monitor == nullptr ) {
        return;
    }
    addRectangle(out, x0, y0, xSize, ySize, 0.0, FRAME_COLOR);
    addRectangle(out, x0, y0, xSize, ySize, FRAME_BORDER, BACKGROUND_COLOR);
    addRectangle(out, x0 + FRAME_BORDER, y0 + FRAME_BORDER,
        (xSize - 2*FRAME_BORDER)*monitor->getCurrentPercent()/100.0,
        ySize - 2*FRAME_BORDER, 0.0, BAR_COLOR);
}

void ProgressMonitorPainter::addRectangle(GizmoPrimitiveSink* out, double x0,
                                          double y0, double xSize,
                                          double ySize, double border,
                                          const ColorRgb& color)
{
    java::ArrayList<Vector3Dd> vertices;

    vertices.add(Vector3Dd(x0 + border, y0 + border, 0));
    vertices.add(Vector3Dd(x0 + xSize - border, y0 + border, 0));
    vertices.add(Vector3Dd(x0 + xSize - border, y0 + ySize - border, 0));
    vertices.add(Vector3Dd(x0 + border, y0 + ySize - border, 0));
    out->addPolygon(vertices, color, 1.0);
}
