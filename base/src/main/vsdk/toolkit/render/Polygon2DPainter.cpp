#include "vsdk/toolkit/render/Polygon2DPainter.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/element/Vertex2D.h"
#include "vsdk/toolkit/environment/geometry/surface/polygon/Polygon2D.h"
#include "vsdk/toolkit/environment/geometry/surface/polygon/_Polygon2DContour.h"
#include "vsdk/toolkit/environment/material/RendererConfiguration.h"
#include "vsdk/toolkit/render/gizmo/Gizmo3DDrawList.h"

constexpr double Polygon2DPainter::CONTOUR_LINE_WIDTH;
constexpr double Polygon2DPainter::VERTEX_POINT_SIZE;

Vector3Dd Polygon2DPainter::toSpace(double x, double y)
{
    return Vector3Dd(x, 0.0, y);
}

void Polygon2DPainter::paint(Gizmo3DDrawList* out, const Polygon2D* polygon,
                             const RendererConfiguration* quality,
                             const ColorRgb& color)
{
    if ( out == nullptr || polygon == nullptr || quality == nullptr ) {
        return;
    }
    if ( quality->isWiresSet() ) {
        paintContours(out, polygon, color);
    }
    if ( quality->isPointsSet() ) {
        paintVertices(out, polygon, color);
    }
}

void Polygon2DPainter::paintContours(Gizmo3DDrawList* out,
                                     const Polygon2D* polygon,
                                     const ColorRgb& color)
{
    for ( long i = 0; i < polygon->loops.size(); i++ ) {
        const _Polygon2DContour* contour = polygon->loops.get(i);
        if ( contour == nullptr || contour->vertices.size() < 2 ) {
            continue;
        }
        long n = contour->vertices.size();
        for ( long j = 0; j < n; j++ ) {
            long next = (j + 1) % n;
            out->addSegment(
                toSpace(contour->vertices.get(j).x, contour->vertices.get(j).y),
                toSpace(contour->vertices.get(next).x,
                    contour->vertices.get(next).y),
                color, CONTOUR_LINE_WIDTH, 0.0);
        }
    }
}

void Polygon2DPainter::paintVertices(Gizmo3DDrawList* out,
                                     const Polygon2D* polygon,
                                     const ColorRgb& color)
{
    for ( long i = 0; i < polygon->loops.size(); i++ ) {
        const _Polygon2DContour* contour = polygon->loops.get(i);
        if ( contour == nullptr ) {
            continue;
        }
        for ( long j = 0; j < contour->vertices.size(); j++ ) {
            out->addPoint(toSpace(contour->vertices.get(j).x,
                contour->vertices.get(j).y), color, VERTEX_POINT_SIZE, 0.0);
        }
    }
}
