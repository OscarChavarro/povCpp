#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/gui/gizmo/InputGizmo.h"
#include "vsdk/toolkit/gui/gizmo/RotateGizmo.h"
#include "vsdk/toolkit/gui/viewport/ViewportElementScaler.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DProjector.h"
#include "vsdk/toolkit/render/gizmo/RotateGizmo2DPainter.h"
#include "vsdk/toolkit/render/gizmo/RotateGizmo3DPainter.h"

namespace {
// Size, in pixels, designed for legacy resolutions
const int BASE_ARC_LABEL_FONT_SIZE = 16;
/// The degree sign, in UTF-8
const char* const DEGREE_SIGN = "\xc2\xb0";
}

RotateGizmo2DPainter::RotateGizmo2DPainter()
{
}

void RotateGizmo2DPainter::paint(Gizmo2DDrawList* out,
    const RotateGizmo* gizmo, const Camera* camera,
    const ViewportElementScaler* scaler)
{
    if ( out == nullptr || gizmo == nullptr || camera == nullptr ) {
        return;
    }
    Gizmo2DProjector projector(camera, out);

    RotateGizmo3DPainter::paint(&projector, gizmo);
    paintArcLabel(projector, gizmo, scaler);
}

void RotateGizmo2DPainter::paintArcLabel(Gizmo2DDrawList* out,
    const RotateGizmo* gizmo, const Camera* camera,
    const ViewportElementScaler* scaler)
{
    if ( out == nullptr || gizmo == nullptr || camera == nullptr ) {
        return;
    }
    Gizmo2DProjector projector(camera, out);
    paintArcLabel(projector, gizmo, scaler);
}

void RotateGizmo2DPainter::paintArcLabel(Gizmo2DProjector& projector,
    const RotateGizmo* gizmo, const ViewportElementScaler* scaler)
{
    Vector3Dd anchor;

    if ( gizmo->getArcLabelPosition(&anchor) ) {
        double p[2];

        if ( projector.projectPoint(anchor, p) ) {
            projector.getGizmo2DDrawList()->addOverlayLabel((int)p[0],
                (int)p[1],
                InputGizmo::format(gizmo->getArcSweepInDegrees(),
                    RotateGizmo::ANGLE_DECIMALS) + DEGREE_SIGN,
                gizmo->getArcColor(),
                scaler->scaleSize(BASE_ARC_LABEL_FONT_SIZE),
                Gizmo2DDrawList::Alignment::CENTER);
        }
    }
}
