#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/gui/gizmo/RotateGizmo.h"
#include "vsdk/toolkit/render/gizmo/GizmoPrimitiveSink.h"
#include "vsdk/toolkit/render/gizmo/RotateGizmo3DPainter.h"

// Definitions of the constants (needed by C++11 when they are odr-used)
constexpr double RotateGizmo3DPainter::ARC_OPACITY;

RotateGizmo3DPainter::RotateGizmo3DPainter()
{
}

void RotateGizmo3DPainter::paint(GizmoPrimitiveSink* out,
                                 const RotateGizmo* gizmo)
{
    if ( out == nullptr || gizmo == nullptr ) {
        return;
    }
    for ( int ring = 0; ring < RotateGizmo::RING_COUNT; ring++ ) {
        ColorRgb color = gizmo->getRingColor(ring);
        java::ArrayList<java::ArrayList<Vector3Dd> > strips =
            gizmo->buildRingStrips(ring);

        for ( long i = 0; i < strips.size(); i++ ) {
            out->addStrip(strips.get(i), color, 1.0);
        }
    }
    out->addStrip(gizmo->buildCameraRingStrip(), gizmo->getCameraRingColor(),
                  1.0);

    //- Translucent arc ---------------------------------------------------
    out->addFanAsPolygon(gizmo->buildArcFan(), gizmo->getArcColor(),
                         ARC_OPACITY);
}
