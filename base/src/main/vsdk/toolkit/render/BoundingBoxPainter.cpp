#include "vsdk/toolkit/render/BoundingBoxPainter.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/render/SelectionCorners.h"
#include "vsdk/toolkit/render/gizmo/GizmoPrimitiveSink.h"

const ColorRgb BoundingBoxPainter::EDGES_COLOR(1, 1, 0);

void BoundingBoxPainter::paintEdges(GizmoPrimitiveSink* out,
                                    const double* minmax)
{
    paintEdges(out, minmax, EDGES_COLOR, 0.0);
}

void BoundingBoxPainter::paintEdges(GizmoPrimitiveSink* out,
                                    const double* minmax,
                                    const ColorRgb& color, double depthBias)
{
    if ( out == nullptr || minmax == nullptr ) {
        return;
    }
    double x0 = minmax[0];
    double y0 = minmax[1];
    double z0 = minmax[2];
    double x1 = minmax[3];
    double y1 = minmax[4];
    double z1 = minmax[5];

    addEdge(out, color, depthBias, x0, y0, z0, x1, y0, z0);
    addEdge(out, color, depthBias, x0, y0, z1, x1, y0, z1);
    addEdge(out, color, depthBias, x0, y1, z0, x1, y1, z0);
    addEdge(out, color, depthBias, x0, y1, z1, x1, y1, z1);

    addEdge(out, color, depthBias, x0, y0, z0, x0, y1, z0);
    addEdge(out, color, depthBias, x1, y0, z0, x1, y1, z0);
    addEdge(out, color, depthBias, x0, y0, z1, x0, y1, z1);
    addEdge(out, color, depthBias, x1, y0, z1, x1, y1, z1);

    addEdge(out, color, depthBias, x0, y0, z0, x0, y0, z1);
    addEdge(out, color, depthBias, x1, y0, z0, x1, y0, z1);
    addEdge(out, color, depthBias, x0, y1, z0, x0, y1, z1);
    addEdge(out, color, depthBias, x1, y1, z0, x1, y1, z1);
}

void BoundingBoxPainter::addEdge(GizmoPrimitiveSink* out,
                                 const ColorRgb& color, double depthBias,
                                 double ax, double ay, double az, double bx,
                                 double by, double bz)
{
    out->addSegment(Vector3Dd(ax, ay, az), Vector3Dd(bx, by, bz),
        color, 1.0, depthBias);
}

void BoundingBoxPainter::paintSelectionCorners(GizmoPrimitiveSink* out,
                                               const double* minmax)
{
    paintSelectionCorners(out, minmax, 0.0);
}

void BoundingBoxPainter::paintSelectionCorners(GizmoPrimitiveSink* out,
                                               const double* minmax,
                                               double depthBias)
{
    if ( out == nullptr ) {
        return;
    }
    java::ArrayList<Vector3Dd> segments =
        SelectionCorners::buildSegments(minmax);
    ColorRgb c = SelectionCorners::getDefaultColor();

    for ( long i = 0; i + 1 < segments.size(); i += 2 ) {
        out->addSegment(segments.get(i), segments.get(i + 1), c, 1.0,
            depthBias);
    }
}
