#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/gui/gizmo/CameraControlGizmo.h"
#include "vsdk/toolkit/render/gizmo/CameraControlGizmo3DPainter.h"
#include "vsdk/toolkit/render/gizmo/GizmoPrimitiveSink.h"

// Definitions of the constants (needed by C++11 when they are odr-used)
constexpr double CameraControlGizmo3DPainter::EDGE_DEPTH_BIAS;

CameraControlGizmo3DPainter::CameraControlGizmo3DPainter()
{
}

RendererConfiguration CameraControlGizmo3DPainter::createPartsQuality()
{
    RendererConfiguration quality;

    quality.setSurfaces(true);
    quality.setWires(false);
    quality.setTexture(false);
    quality.setBumpMap(false);
    quality.setNormals(false);
    quality.setShadingType(RendererConfiguration::SHADING_TYPE_GOURAUD);
    return quality;
}

void CameraControlGizmo3DPainter::paintEdges(GizmoPrimitiveSink* out,
    CameraControlGizmo* gizmo, double lineWidth)
{
    if ( out == nullptr || gizmo == nullptr || !gizmo->isVisible() ) {
        return;
    }
    ColorRgb lineColor = gizmo->getLineColor();

    for ( int p = 0; p < CameraControlGizmo::NUMBER_OF_PARTS; p++ ) {
        java::ArrayList<float> positions = gizmo->getEdgeSegments(p);

        for ( long i = 0; i + 5 < positions.size(); i += 6 ) {
            out->addSegment(
                Vector3Dd(positions.get(i), positions.get(i + 1),
                          positions.get(i + 2)),
                Vector3Dd(positions.get(i + 3), positions.get(i + 4),
                          positions.get(i + 5)),
                lineColor, lineWidth, EDGE_DEPTH_BIAS);
        }
    }
}
