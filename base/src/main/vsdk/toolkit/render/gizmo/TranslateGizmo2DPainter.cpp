#include <cmath>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/common/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/geometry/Geometry.h"
#include "vsdk/toolkit/environment/geometry/volume/Arrow.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/gui/gizmo/ReferenceFrameGizmo.h"
#include "vsdk/toolkit/gui/gizmo/TranslateGizmo.h"
#include "vsdk/toolkit/gui/viewport/ViewportElementScaler.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DProjector.h"
#include "vsdk/toolkit/render/gizmo/TranslateGizmo2DPainter.h"
#include "vsdk/toolkit/render/gizmo/TranslateGizmo3DPainter.h"

namespace {
const ColorRgb HIGHLIGHT_COLOR(1, 1, 0);
// Sizes, in pixels, designed for legacy resolutions
const int BASE_LABEL_FONT_SIZE = 14;
const int BASE_LABEL_OFFSET_X = -3;
const int BASE_LABEL_OFFSET_Y = 12;

const ReferenceFrameGizmo& axes()
{
    static const ReferenceFrameGizmo AXES;
    return AXES;
}
}

TranslateGizmo2DPainter::TranslateGizmo2DPainter()
{
}

void TranslateGizmo2DPainter::paint(Gizmo2DDrawList* out,
    TranslateGizmo* gizmo, const Camera* camera,
    const ViewportElementScaler* scaler)
{
    if ( out == nullptr || gizmo == nullptr || camera == nullptr ) {
        return;
    }
    Gizmo2DProjector projector(camera, out);
    TranslateGizmo3DPainter::paint(&projector, gizmo);
    paintLabels(projector, gizmo, scaler);
}

void TranslateGizmo2DPainter::paintLabels(Gizmo2DDrawList* out,
    TranslateGizmo* gizmo, const Camera* camera,
    const ViewportElementScaler* scaler)
{
    if ( out == nullptr || gizmo == nullptr || camera == nullptr ) {
        return;
    }
    Gizmo2DProjector projector(camera, out);
    paintLabels(projector, gizmo, scaler);
}

void TranslateGizmo2DPainter::paintLabels(Gizmo2DProjector& projector,
    TranslateGizmo* gizmo, const ViewportElementScaler* scaler)
{
    int fontSize = scaler->scaleSize(BASE_LABEL_FONT_SIZE);
    double offsetX = std::floor(scaler->scaleLength(BASE_LABEL_OFFSET_X) + 0.5);
    double offsetY = std::floor(scaler->scaleLength(BASE_LABEL_OFFSET_Y) + 0.5);
    java::ArrayList<SimpleBody*>& things = gizmo->getElements();

    for ( int i = 0; i < things.size() &&
              i < ReferenceFrameGizmo::NUMBER_OF_AXES; i++ ) {
        SimpleBody* r = things.get(i);
        Geometry* g = r->getGeometry();

        if ( g == nullptr ) {
            continue;
        }
        double tip = 1;
        Arrow* a = dynamic_cast<Arrow*>(g);
        if ( a != nullptr ) {
            tip = (a->getHeadLength() + a->getBaseLength()) * 1.1;
        }
        Matrix4x4d R = Matrix4x4d().translation(r->getPosition())
            .multiply(r->getRotation());
        double p[2];

        if ( projector.projectPoint(R.multiply(Vector3Dd(0, 0, tip)), p) ) {
            bool highlighted = HIGHLIGHT_COLOR.distance(
                r->getMaterial()->getDiffuse()) < VSDK::EPSILON;
            ColorRgb color = axes().getAxisColor(i);
            if ( highlighted ) {
                color = HIGHLIGHT_COLOR;
            }

            projector.getGizmo2DDrawList()->addOverlayLabel(
                (int)p[0] + offsetX, (int)p[1] + offsetY,
                axes().getAxisLabel(i), color, fontSize,
                Gizmo2DDrawList::Alignment::LOWER_LEFT);
        }
    }
}
