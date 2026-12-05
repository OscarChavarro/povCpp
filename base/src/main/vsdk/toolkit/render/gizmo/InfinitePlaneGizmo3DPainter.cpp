#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/gui/gizmo/InfinitePlaneGizmo.h"
#include "vsdk/toolkit/render/gizmo/GizmoPrimitiveSink.h"
#include "vsdk/toolkit/render/gizmo/InfinitePlaneGizmo3DPainter.h"

// Definitions of the constants (needed by C++11 when they are odr-used)
constexpr double InfinitePlaneGizmo3DPainter::LINE_WIDTH;

InfinitePlaneGizmo3DPainter::InfinitePlaneGizmo3DPainter()
{
}

void InfinitePlaneGizmo3DPainter::paint(GizmoPrimitiveSink* out,
    const InfinitePlaneGizmo* gizmo, Camera* camera)
{
    if ( out == nullptr || gizmo == nullptr || camera == nullptr ||
         !gizmo->isVisible() ) {
        return;
    }
    Vector3Dd corners[4];

    if ( !gizmo->buildFrameCorners(camera, corners) ) {
        return;
    }
    // C++ port note: the frame color is a value, never null
    ColorRgb color = gizmo->getFrameColor();

    for ( int i = 0; i < 4; i++ ) {
        out->addSegment(corners[i], corners[(i + 1) % 4], color, LINE_WIDTH,
                        0.0);
    }
}
