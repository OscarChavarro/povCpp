#include "vsdk/toolkit/render/TorusPainter.h"

#include "java/lang/Math.h"
#include "vsdk/toolkit/environment/geometry/volume/Torus.h"
#include "vsdk/toolkit/render/GeometryTessellator.h"
#include "vsdk/toolkit/render/gizmo/Gizmo3DDrawList.h"
#include "vsdk/toolkit/render/gizmo/GizmoPrimitiveSink.h"

const ColorRgb TorusPainter::POINT_COLOR(1, 0, 0);
const ColorRgb TorusPainter::WIRE_COLOR(1, 1, 1);
const ColorRgb TorusPainter::NORMAL_COLOR(1, 1, 0);
constexpr double TorusPainter::NORMAL_LENGTH;
constexpr double TorusPainter::POINT_SIZE;
constexpr double TorusPainter::LINE_WIDTH;

Vector3Dd TorusPainter::pointAt(const Torus* torus, int i, int j,
                                int majorSegments, int minorSegments)
{
    return GeometryTessellator::torusPoint(torus->getMajorRadius(),
        torus->getMinorRadius(), 2 * java::Math::PI * i / majorSegments,
        2 * java::Math::PI * j / minorSegments);
}

void TorusPainter::paintPoints(Gizmo3DDrawList* out, const Torus* torus,
                               int majorSegments, int minorSegments)
{
    for ( int i = 0; i < majorSegments; i++ ) {
        for ( int j = 0; j < minorSegments; j++ ) {
            out->addPoint(pointAt(torus, i, j, majorSegments, minorSegments),
                POINT_COLOR, POINT_SIZE, 0.0);
        }
    }
}

void TorusPainter::paintWires(GizmoPrimitiveSink* out, const Torus* torus,
                              int majorSegments, int minorSegments)
{
    for ( int i = 0; i < majorSegments; i++ ) {
        for ( int j = 0; j < minorSegments; j++ ) {
            Vector3Dd p = pointAt(torus, i, j, majorSegments, minorSegments);
            out->addSegment(p,
                pointAt(torus, i, j + 1, majorSegments, minorSegments),
                WIRE_COLOR, LINE_WIDTH, 0.0);
            out->addSegment(p,
                pointAt(torus, i + 1, j, majorSegments, minorSegments),
                WIRE_COLOR, LINE_WIDTH, 0.0);
        }
    }
}

void TorusPainter::paintVertexNormals(GizmoPrimitiveSink* out,
                                      const Torus* torus, int majorSegments,
                                      int minorSegments)
{
    for ( int i = 0; i < majorSegments; i++ ) {
        double w = 2 * java::Math::PI * i / majorSegments;
        for ( int j = 0; j < minorSegments; j++ ) {
            double v = 2 * java::Math::PI * j / minorSegments;
            Vector3Dd p = pointAt(torus, i, j, majorSegments, minorSegments);
            Vector3Dd n = GeometryTessellator::torusNormal(w, v);
            out->addSegment(p, p.add(n.multiply(NORMAL_LENGTH)),
                NORMAL_COLOR, LINE_WIDTH, 0.0);
        }
    }
}
